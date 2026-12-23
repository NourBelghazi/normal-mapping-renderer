#include "gpu/command_list.h"

#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/graphics_pipeline.h"
#include "gpu/render_target.h"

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
    }
    throw std::invalid_argument("Unknown resource state");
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

void CommandList::transition(const RenderTarget& target, ResourceState before,
                             ResourceState after) {
    const D3D12_RESOURCE_BARRIER barrier = {
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {.pResource = target.resource,
                       .Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                       .StateBefore = toNativeState(before),
                       .StateAfter = toNativeState(after)}};
    list_->ResourceBarrier(1, &barrier);
}

void CommandList::bindRenderTarget(const RenderTarget& target) {
    const D3D12_CPU_DESCRIPTOR_HANDLE view = {target.viewAddress};
    list_->OMSetRenderTargets(1, &view, FALSE, nullptr);

    const D3D12_VIEWPORT viewport = {.Width = static_cast<float>(target.width),
                                     .Height = static_cast<float>(target.height),
                                     .MinDepth = D3D12_MIN_DEPTH,
                                     .MaxDepth = D3D12_MAX_DEPTH};
    list_->RSSetViewports(1, &viewport);

    // Unlike OpenGL, the scissor test is always on, and its default rectangle is empty.
    const D3D12_RECT scissor = {.right = static_cast<LONG>(target.width),
                                .bottom = static_cast<LONG>(target.height)};
    list_->RSSetScissorRects(1, &scissor);
}

void CommandList::clear(const RenderTarget& target, const LinearColor& color) {
    list_->ClearRenderTargetView({target.viewAddress}, color.data(), 0, nullptr);
}

void CommandList::bindPipeline(const GraphicsPipeline& pipeline) {
    list_->SetGraphicsRootSignature(&pipeline.rootSignature());
    list_->SetPipelineState(&pipeline.state());
    list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void CommandList::drawTriangles(std::uint32_t vertexCount) {
    list_->DrawInstanced(vertexCount, 1, 0, 0);
}

} // namespace gpu
