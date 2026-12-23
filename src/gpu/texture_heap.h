#pragma once

#include <cstdint>
#include <wrl/client.h>

struct ID3D12DescriptorHeap;

namespace gpu {

class Device;
class Resource;

// Table of descriptors through which shaders find their textures.
class TextureHeap {
public:
    // The device must outlive the heap.
    TextureHeap(const Device& device, std::uint32_t capacity);
    ~TextureHeap();
    TextureHeap(const TextureHeap&) = delete;
    TextureHeap& operator=(const TextureHeap&) = delete;
    TextureHeap(TextureHeap&&) = delete;
    TextureHeap& operator=(TextureHeap&&) = delete;

    // Returns the GPU address of the new descriptor. Consecutive calls give consecutive
    // descriptors, so the first address designates the whole group.
    std::uint64_t add(const Resource& texture);

    [[nodiscard]] ID3D12DescriptorHeap& native() const { return *heap_.Get(); }

private:
    const Device& device_;
    std::uint32_t capacity_;
    std::uint32_t count_ = 0;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> heap_;
};

} // namespace gpu
