#include "gpu/texture_heap.h"

#include "gpu/device.h"
#include "gpu/resource.h"
#include "gpu/resource_creation.h"

#include <d3d12.h>
#include <stdexcept>

namespace gpu {

TextureHeap::TextureHeap(const Device& device, std::uint32_t capacity)
    : device_(device), capacity_(capacity),
      heap_(createDescriptorHeap(device, {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                                          .NumDescriptors = capacity,
                                          .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE})) {}

TextureHeap::~TextureHeap() = default;

std::uint64_t TextureHeap::add(const Resource& texture) {
    if (count_ == capacity_) {
        throw std::runtime_error("The texture heap is full");
    }
    const std::uint64_t offset =
        std::uint64_t{count_} *
        device_.native().GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    ++count_;
    // No description: the view covers every mip level, in the format of the texture.
    device_.native().CreateShaderResourceView(
        &texture.native(), nullptr, {heap_->GetCPUDescriptorHandleForHeapStart().ptr + offset});
    return heap_->GetGPUDescriptorHandleForHeapStart().ptr + offset;
}

} // namespace gpu
