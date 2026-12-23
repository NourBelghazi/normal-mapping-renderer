#pragma once

#include <cstddef>
#include <cstdint>

struct ID3D12Resource;

namespace gpu {

struct Extent {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

// Non-owning view of a texture that can be drawn to.
struct RenderTarget {
    ID3D12Resource* resource = nullptr;
    // Address of its render target view: a D3D12_CPU_DESCRIPTOR_HANDLE.
    std::size_t viewAddress = 0;
    Extent size;
};

} // namespace gpu
