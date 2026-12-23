#include "gpu/constant_buffer.h"

#include "gpu/device.h"
#include "gpu/frame_scheduler.h"
#include "gpu/resource_creation.h"

#include <cstring>
#include <d3d12.h>
#include <stdexcept>

namespace gpu {
namespace {

constexpr std::size_t kRegionByteCount = std::size_t{16} * 1024;
constexpr std::size_t kAlignment = D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT;

std::size_t alignUp(std::size_t byteCount) {
    return (byteCount + kAlignment - 1) / kAlignment * kAlignment;
}

ResourceRequest requestBuffer() {
    return {.heapType = D3D12_HEAP_TYPE_UPLOAD,
            .description = describeBuffer(kRegionByteCount * kFramesInFlight),
            .initialState = D3D12_RESOURCE_STATE_GENERIC_READ};
}

} // namespace

ConstantBuffer::ConstantBuffer(const Device& device)
    : buffer_(createCommittedResource(device, requestBuffer(), "constant buffer")),
      memory_(buffer_.native()) {}

void ConstantBuffer::beginFrame(std::size_t frameIndex) {
    offset_ = frameIndex * kRegionByteCount;
    regionEnd_ = offset_ + kRegionByteCount;
}

std::uint64_t ConstantBuffer::pushBytes(std::span<const std::byte> bytes) {
    if (offset_ + bytes.size() > regionEnd_) {
        throw std::runtime_error("The constant buffer is too small for this frame");
    }
    std::memcpy(memory_.data() + offset_, bytes.data(), bytes.size());
    const std::uint64_t address = buffer_.native().GetGPUVirtualAddress() + offset_;
    offset_ += alignUp(bytes.size());
    return address;
}

} // namespace gpu
