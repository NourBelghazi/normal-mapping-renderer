#pragma once

#include "gpu/command_list.h"
#include "gpu/resource.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <wrl/client.h>

struct ID3D12CommandAllocator;

namespace gpu {

class CommandQueue;
class Device;

enum class TextureEncoding : std::uint8_t {
    // Colors: the GPU converts them to linear light when a shader reads them.
    Srgb,
    // Data such as normals: read as stored.
    Linear
};

struct MipLevel {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    // RGBA, 8 bits per channel, rows without padding.
    std::span<const std::uint8_t> rgba;
};

// Copies data to memory that only the GPU can access, which is the fastest for it to read.
class Uploader {
public:
    // The queue must outlive the uploader.
    Uploader(const Device& device, CommandQueue& queue);
    ~Uploader();
    Uploader(const Uploader&) = delete;
    Uploader& operator=(const Uploader&) = delete;
    Uploader(Uploader&&) = delete;
    Uploader& operator=(Uploader&&) = delete;

    // The returned resources hold their data only once finish() has returned.
    [[nodiscard]] Resource createBuffer(std::span<const std::byte> content);
    [[nodiscard]] Resource createTexture(std::span<const MipLevel> levels,
                                         TextureEncoding encoding);

    // Runs the copies and waits for them. Call it exactly once, after the last creation.
    void finish();

private:
    // Memory visible to both the CPU and the GPU, kept alive until the copies are done.
    [[nodiscard]] ID3D12Resource& createStagingBuffer(std::uint64_t byteCount);

    const Device& device_;
    CommandQueue& queue_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator_;
    CommandList commandList_;
    std::vector<Resource> stagingBuffers_;
};

} // namespace gpu
