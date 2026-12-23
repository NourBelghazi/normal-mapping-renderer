#include "gpu/depth_buffer.h"

#include "gpu/device.h"
#include "gpu/formats.h"
#include "gpu/resource_creation.h"

#include <d3d12.h>

namespace gpu {
namespace {

Resource createDepthTexture(const Device& device, const Extent& size) {
    D3D12_RESOURCE_DESC description = describeTexture(kDepthFormat, size.width, size.height);
    description.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    const D3D12_CLEAR_VALUE clearValue = {.Format = kDepthFormat,
                                          .DepthStencil = {.Depth = D3D12_MAX_DEPTH}};
    // Never read by a shader, so it stays in the writable state and needs no transition.
    return Resource(createCommittedResource(device,
                                            {.description = description,
                                             .initialState = D3D12_RESOURCE_STATE_DEPTH_WRITE,
                                             .clearValue = &clearValue},
                                            "depth buffer"));
}

} // namespace

DepthBuffer::DepthBuffer(const Device& device, const Extent& size)
    : texture_(createDepthTexture(device, size)),
      viewHeap_(createDescriptorHeap(
          device, {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV, .NumDescriptors = 1})) {
    device.native().CreateDepthStencilView(&texture_.native(), nullptr, {viewAddress()});
}

DepthBuffer::~DepthBuffer() = default;
DepthBuffer::DepthBuffer(DepthBuffer&&) noexcept = default;
DepthBuffer& DepthBuffer::operator=(DepthBuffer&&) noexcept = default;

std::size_t DepthBuffer::viewAddress() const {
    return viewHeap_->GetCPUDescriptorHandleForHeapStart().ptr;
}

} // namespace gpu
