#pragma once

#include "gpu/mapped_memory.h"
#include "gpu/resource.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace gpu {

class Device;

// Shader constants rewritten every frame. Each frame in flight has its own region, so the CPU
// never overwrites values that the GPU is still reading.
class ConstantBuffer {
public:
    explicit ConstantBuffer(const Device& device);

    // Discards what was written the last time this frame index was used.
    void beginFrame(std::size_t frameIndex);

    // Returns the GPU address of the copy, valid until this frame index is used again.
    template <typename Constants> [[nodiscard]] std::uint64_t push(const Constants& constants) {
        return pushBytes(std::as_bytes(std::span(&constants, 1)));
    }

private:
    [[nodiscard]] std::uint64_t pushBytes(std::span<const std::byte> bytes);

    Resource buffer_;
    // Stays mapped: D3D12 allows it for upload buffers.
    MappedMemory memory_;
    std::size_t offset_ = 0;
    std::size_t regionEnd_ = 0;
};

} // namespace gpu
