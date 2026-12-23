#pragma once

#include <cstdint>
#include <d3d12.h>
#include <string_view>
#include <wrl/client.h>

// Internal to src/gpu: this header exposes D3D12 types.
namespace gpu {

class Device;

struct ResourceRequest {
    D3D12_HEAP_TYPE heapType = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC description = {};
    D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_COMMON;
    // Drawing surfaces only: the color or depth that makes clearing fast.
    const D3D12_CLEAR_VALUE* clearValue = nullptr;
};

[[nodiscard]] D3D12_RESOURCE_DESC describeBuffer(std::uint64_t byteCount);
[[nodiscard]] D3D12_RESOURCE_DESC describeTexture(DXGI_FORMAT format, std::uint32_t width,
                                                  std::uint32_t height);

// Allocates memory for this resource alone. Throws an error containing `name` on failure.
[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Resource>
createCommittedResource(const Device& device, const ResourceRequest& request,
                        std::string_view name);

[[nodiscard]] Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>
createDescriptorHeap(const Device& device, const D3D12_DESCRIPTOR_HEAP_DESC& description);

} // namespace gpu
