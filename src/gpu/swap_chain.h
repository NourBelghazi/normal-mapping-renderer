#pragma once

#include "gpu/render_target.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <windows.h>
#include <wrl/client.h>

struct ID3D12DescriptorHeap;
struct ID3D12Resource;
struct IDXGISwapChain3;

namespace gpu {

class CommandQueue;
class Device;

// Images shown in turn by a window. They are in ResourceState::Present between frames.
class SwapChain {
public:
    // The device must outlive the swap chain.
    SwapChain(const Device& device, const CommandQueue& queue, HWND window);
    ~SwapChain();
    SwapChain(const SwapChain&) = delete;
    SwapChain& operator=(const SwapChain&) = delete;
    SwapChain(SwapChain&&) = delete;
    SwapChain& operator=(SwapChain&&) = delete;

    [[nodiscard]] RenderTarget currentBackBuffer() const;

    // Shows the current back buffer at the next vertical blank.
    void present();

    // Matches the window's new size. The GPU must be idle: every back buffer is replaced.
    void resizeToWindow();

private:
    static constexpr std::uint32_t kBackBufferCount = 2;

    void createSwapChain(const CommandQueue& queue, HWND window);
    void createViewHeap();
    void acquireBackBuffers();
    [[nodiscard]] std::size_t viewAddress(std::uint32_t bufferIndex) const;

    const Device& device_;
    Microsoft::WRL::ComPtr<IDXGISwapChain3> swapChain_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> viewHeap_;
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, kBackBufferCount> backBuffers_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

} // namespace gpu
