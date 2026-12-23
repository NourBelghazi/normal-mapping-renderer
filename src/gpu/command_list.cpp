#include "gpu/command_list.h"

#include "gpu/depth_buffer.h"
#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/formats.h"
#include "gpu/graphics_pipeline.h"
#include "gpu/render_target.h"
#include "gpu/resource.h"
#include "gpu/root_signature.h"
#include "gpu/texture_heap.h"

#include <d3d12.h>
#include <stdexcept>

namespace gpu {
namespace {

D3D12_RESOURCE_STATES toNativeState(ResourceState state) {
    switch (state) {
    case ResourceState::Present:
        return D3D12_RESOURCE_STATE_PRESENT;
    case ResourceState::RenderTarget:
        return D3D12_RESOURCE_STATE_RENDER_TARGET;
    case ResourceState::CopySource:
        return D3D12_RESOURCE_STATE_COPY_SOURCE;
    case ResourceState::CopyDestination:
        return D3D12_RESOURCE_STATE_COPY_DEST;
    case ResourceState::PixelShaderResource:
        return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    }
    throw std::invalid_argument("Unknown resource state");
}

void setFullViewport(ID3D12GraphicsCommandList& list, const Extent& size) {
    const D3D12_VIEWPORT viewport = {.Width = static_cast<float>(size.width),
                                     .Height = static_cast<float>(size.height),
                                     .MinDepth = D3D12_MIN_DEPTH,
                                     .MaxDepth = D3D12_MAX_DEPTH};
    list.RSSetViewports(1, &viewport);
}

} // namespace

CommandList::CommandList(const Device& device, ID3D12CommandAllocator& allocator) {
    throwIfFailed(device.native().CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, &allocator,
                                                    nullptr, IID_PPV_ARGS(&list_)),
                  "Create command list");
    // Lists are created open, but beginRecording expects a closed one.
    endRecording();
}

CommandList::~CommandList() = default;

void CommandList::beginRecording(ID3D12CommandAllocator& allocator) {
    throwIfFailed(list_->Reset(&allocator, nullptr), "Reset command list");
}

void CommandList::endRecording() {
    throwIfFailed(list_->Close(), "Close command list");
}

void CommandList::transition(ID3D12Resource& resource, ResourceState before, ResourceState after) {
    const D3D12_RESOURCE_BARRIER barrier = {
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {.pResource = &resource,
                       .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                       .StateBefore = toNativeState(before),
                       .StateAfter = toNativeState(after)}};
    list_->ResourceBarrier(1, &barrier);
}

void CommandList::bindRenderTarget(const RenderTarget& target) {
    const D3D12_CPU_DESCRIPTOR_HANDLE colorView = {target.viewAddress};
    list_->OMSetRenderTargets(1, &colorView, FALSE, nullptr);
    setFullViewport(*list_.Get(), target.size);
    restrictDrawingTo({.left = 0, .right = target.size.width}, target);
}

void CommandList::bindRenderTarget(const RenderTarget& target, const DepthBuffer& depth) {
    const D3D12_CPU_DESCRIPTOR_HANDLE colorView = {target.viewAddress};
    const D3D12_CPU_DESCRIPTOR_HANDLE depthView = {depth.viewAddress()};
    list_->OMSetRenderTargets(1, &colorView, FALSE, &depthView);
    setFullViewport(*list_.Get(), target.size);
    restrictDrawingTo({.left = 0, .right = target.size.width}, target);
}

void CommandList::restrictDrawingTo(const PixelColumns& columns, const RenderTarget& target) {
    // Unlike OpenGL, the scissor test is always on, and its default rectangle is empty.
    const D3D12_RECT scissor = {.left = static_cast<LONG>(columns.left),
                                .right = static_cast<LONG>(columns.right),
                                .bottom = static_cast<LONG>(target.size.height)};
    list_->RSSetScissorRects(1, &scissor);
}

void CommandList::clear(const RenderTarget& target, const LinearColor& color) {
    list_->ClearRenderTargetView({target.viewAddress}, color.data(), 0, nullptr);
}

void CommandList::clear(const DepthBuffer& depth) {
    list_->ClearDepthStencilView({depth.viewAddress()}, D3D12_CLEAR_FLAG_DEPTH, D3D12_MAX_DEPTH, 0,
                                 0, nullptr);
}

void CommandList::bindShaderInputs(const RootSignature& rootSignature,
                                   const TextureHeap& textures) {
    ID3D12DescriptorHeap* const heap = &textures.native();
    list_->SetDescriptorHeaps(1, &heap);
    list_->SetGraphicsRootSignature(&rootSignature.native());
}

void CommandList::bindConstants(std::uint32_t bufferIndex, std::uint64_t gpuAddress) {
    list_->SetGraphicsRootConstantBufferView(bufferIndex, gpuAddress);
}

void CommandList::bindTextures(const RootSignature& rootSignature, std::uint64_t gpuAddress) {
    list_->SetGraphicsRootDescriptorTable(rootSignature.textureTableIndex(), {gpuAddress});
}

void CommandList::bindPipeline(const GraphicsPipeline& pipeline) {
    list_->SetPipelineState(&pipeline.native());
    list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void CommandList::bindVertices(const Resource& buffer, std::uint32_t vertexByteCount) {
    ID3D12Resource& native = buffer.native();
    const D3D12_VERTEX_BUFFER_VIEW view = {.BufferLocation = native.GetGPUVirtualAddress(),
                                           .SizeInBytes = static_cast<UINT>(native.GetDesc().Width),
                                           .StrideInBytes = vertexByteCount};
    list_->IASetVertexBuffers(0, 1, &view);
}

void CommandList::bindIndices(const Resource& buffer) {
    ID3D12Resource& native = buffer.native();
    const D3D12_INDEX_BUFFER_VIEW view = {.BufferLocation = native.GetGPUVirtualAddress(),
                                          .SizeInBytes = static_cast<UINT>(native.GetDesc().Width),
                                          .Format = kIndexFormat};
    list_->IASetIndexBuffer(&view);
}

void CommandList::drawIndexedTriangles(std::uint32_t indexCount) {
    list_->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}

} // namespace gpu
