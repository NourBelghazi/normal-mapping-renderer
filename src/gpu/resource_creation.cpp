#include "gpu/resource_creation.h"

#include "gpu/device.h"
#include "gpu/error.h"

#include <format>
#include <string>

using Microsoft::WRL::ComPtr;

namespace gpu {

D3D12_RESOURCE_DESC describeBuffer(std::uint64_t byteCount) {
    return {.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER,
            .Width = byteCount,
            .Height = 1,
            .DepthOrArraySize = 1,
            .MipLevels = 1,
            .SampleDesc = {.Count = 1},
            .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
}

D3D12_RESOURCE_DESC describeTexture(DXGI_FORMAT format, std::uint32_t width, std::uint32_t height) {
    return {.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
            .Width = width,
            .Height = height,
            .DepthOrArraySize = 1,
            .MipLevels = 1,
            .Format = format,
            .SampleDesc = {.Count = 1}};
}

ComPtr<ID3D12Resource> createCommittedResource(const Device& device, const ResourceRequest& request,
                                               std::string_view name) {
    const D3D12_HEAP_PROPERTIES heap = {.Type = request.heapType};
    ComPtr<ID3D12Resource> resource;
    throwIfFailed(device.native().CreateCommittedResource(
                      &heap, D3D12_HEAP_FLAG_NONE, &request.description, request.initialState,
                      request.clearValue, IID_PPV_ARGS(&resource)),
                  std::format("Create {}", name));
    // Shown by PIX and by the debug layer.
    throwIfFailed(resource->SetName(std::wstring(name.begin(), name.end()).c_str()),
                  std::format("Name {}", name));
    return resource;
}

ComPtr<ID3D12DescriptorHeap> createDescriptorHeap(const Device& device,
                                                  const D3D12_DESCRIPTOR_HEAP_DESC& description) {
    ComPtr<ID3D12DescriptorHeap> heap;
    throwIfFailed(device.native().CreateDescriptorHeap(&description, IID_PPV_ARGS(&heap)),
                  "Create descriptor heap");
    return heap;
}

} // namespace gpu
