#pragma once

#include "gpu/render_target.h"
#include "gpu/resource.h"

#include <cstddef>
#include <wrl/client.h>

struct ID3D12DescriptorHeap;

namespace gpu {

class Device;

// Keeps the distance of the closest surface for each pixel.
class DepthBuffer {
public:
    DepthBuffer(const Device& device, const Extent& size);
    ~DepthBuffer();
    DepthBuffer(const DepthBuffer&) = delete;
    DepthBuffer& operator=(const DepthBuffer&) = delete;
    DepthBuffer(DepthBuffer&&) noexcept;
    DepthBuffer& operator=(DepthBuffer&&) noexcept;

    // Address of its depth stencil view: a D3D12_CPU_DESCRIPTOR_HANDLE.
    [[nodiscard]] std::size_t viewAddress() const;

private:
    Resource texture_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> viewHeap_;
};

} // namespace gpu
