#pragma once

#include <dxgiformat.h>

namespace gpu {

// Flip-model swap chains refuse sRGB buffers, but accept an sRGB view on a UNORM buffer. The view
// makes the GPU encode linear shader output to sRGB on write.
// https://learn.microsoft.com/windows/win32/direct3ddxgi/converting-data-color-space
inline constexpr DXGI_FORMAT kBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
inline constexpr DXGI_FORMAT kRenderTargetViewFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
inline constexpr DXGI_FORMAT kDepthFormat = DXGI_FORMAT_D32_FLOAT;
inline constexpr DXGI_FORMAT kIndexFormat = DXGI_FORMAT_R32_UINT;

} // namespace gpu
