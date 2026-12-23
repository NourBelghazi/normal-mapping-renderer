#include "gpu/offscreen_target.h"

#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/formats.h"
#include "gpu/resource_creation.h"

#include <cstring>
#include <d3d12.h>

namespace gpu {
namespace {

constexpr std::uint32_t kBytesPerPixel = 4;

// Copies between textures and buffers need rows aligned to 256 bytes.
std::uint32_t paddedRowByteCount(std::uint32_t width) {
    constexpr std::uint32_t alignment = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;
    return (width * kBytesPerPixel + alignment - 1) / alignment * alignment;
}

Resource createTargetTexture(const Device& device, const Extent& size,
                             const LinearColor& clearColor) {
    D3D12_RESOURCE_DESC description =
        describeTexture(kRenderTargetViewFormat, size.width, size.height);
    description.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    D3D12_CLEAR_VALUE clearValue = {.Format = kRenderTargetViewFormat};
    std::memcpy(clearValue.Color, clearColor.data(), sizeof(clearValue.Color));
    return Resource(createCommittedResource(device,
                                            {.description = description,
                                             .initialState = D3D12_RESOURCE_STATE_RENDER_TARGET,
                                             .clearValue = &clearValue},
                                            "offscreen target"));
}

Resource createReadbackBuffer(const Device& device, const Extent& size) {
    const std::uint64_t byteCount = std::uint64_t{paddedRowByteCount(size.width)} * size.height;
    return Resource(createCommittedResource(device,
                                            {.heapType = D3D12_HEAP_TYPE_READBACK,
                                             .description = describeBuffer(byteCount),
                                             .initialState = D3D12_RESOURCE_STATE_COPY_DEST},
                                            "readback buffer"));
}

} // namespace

OffscreenTarget::OffscreenTarget(const Device& device, const Extent& size,
                                 const LinearColor& clearColor)
    : size_(size), texture_(createTargetTexture(device, size, clearColor)),
      readbackBuffer_(createReadbackBuffer(device, size)),
      viewHeap_(createDescriptorHeap(
          device, {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV, .NumDescriptors = 1})) {
    device.native().CreateRenderTargetView(&texture_.native(), nullptr,
                                           viewHeap_->GetCPUDescriptorHandleForHeapStart());
}

OffscreenTarget::~OffscreenTarget() = default;

RenderTarget OffscreenTarget::renderTarget() const {
    return {.resource = &texture_.native(),
            .viewAddress = viewHeap_->GetCPUDescriptorHandleForHeapStart().ptr,
            .size = size_};
}

void OffscreenTarget::recordReadback(CommandList& commandList) const {
    const D3D12_TEXTURE_COPY_LOCATION source = {.pResource = &texture_.native(),
                                                .Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};
    const D3D12_TEXTURE_COPY_LOCATION destination = {
        .pResource = &readbackBuffer_.native(),
        .Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,
        .PlacedFootprint = {.Footprint = {.Format = kRenderTargetViewFormat,
                                          .Width = size_.width,
                                          .Height = size_.height,
                                          .Depth = 1,
                                          .RowPitch = paddedRowByteCount(size_.width)}}};

    commandList.transition(texture_.native(), ResourceState::RenderTarget,
                           ResourceState::CopySource);
    commandList.native().CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
    commandList.transition(texture_.native(), ResourceState::CopySource,
                           ResourceState::RenderTarget);
}

std::vector<std::uint8_t> OffscreenTarget::readPixels() const {
    void* address = nullptr;
    throwIfFailed(readbackBuffer_.native().Map(0, nullptr, &address), "Map readback buffer");
    const auto* const rows = static_cast<const std::uint8_t*>(address);

    std::vector<std::uint8_t> pixels;
    const std::size_t rowByteCount = std::size_t{size_.width} * kBytesPerPixel;
    pixels.reserve(rowByteCount * size_.height);
    for (std::size_t row = 0; row < size_.height; ++row) {
        const std::uint8_t* const start = rows + row * paddedRowByteCount(size_.width);
        pixels.insert(pixels.end(), start, start + rowByteCount);
    }

    constexpr D3D12_RANGE nothingWritten = {.Begin = 0, .End = 0};
    readbackBuffer_.native().Unmap(0, &nothingWritten);
    return pixels;
}

} // namespace gpu
