#include "gpu/swap_chain.h"

#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/formats.h"

#include <d3d12.h>
#include <dxgi1_6.h>

using Microsoft::WRL::ComPtr;

namespace gpu {

SwapChain::SwapChain(const Device& device, const CommandQueue& queue, HWND window)
    : device_(device) {
    createSwapChain(queue, window);
    createViewHeap();
    acquireBackBuffers();
}

SwapChain::~SwapChain() = default;

void SwapChain::createSwapChain(const CommandQueue& queue, HWND window) {
    // Width and height stay 0: DXGI then uses the size of the window.
    const DXGI_SWAP_CHAIN_DESC1 description = {.Format = kBackBufferFormat,
                                               .SampleDesc = {.Count = 1},
                                               .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
                                               .BufferCount = kBackBufferCount,
                                               .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD};
    ComPtr<IDXGISwapChain1> swapChain;
    throwIfFailed(device_.factory().CreateSwapChainForHwnd(&queue.native(), window, &description,
                                                           nullptr, nullptr, &swapChain),
                  "Create swap chain");
    throwIfFailed(swapChain.As(&swapChain_), "Query IDXGISwapChain3");
    throwIfFailed(device_.factory().MakeWindowAssociation(window, DXGI_MWA_NO_ALT_ENTER),
                  "Disable exclusive fullscreen");
}

void SwapChain::createViewHeap() {
    const D3D12_DESCRIPTOR_HEAP_DESC description = {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
                                                    .NumDescriptors = kBackBufferCount};
    throwIfFailed(device_.native().CreateDescriptorHeap(&description, IID_PPV_ARGS(&viewHeap_)),
                  "Create render target view heap");
}

void SwapChain::acquireBackBuffers() {
    const D3D12_RENDER_TARGET_VIEW_DESC viewDescription = {
        .Format = kRenderTargetViewFormat, .ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D};
    for (std::uint32_t index = 0; index < kBackBufferCount; ++index) {
        throwIfFailed(swapChain_->GetBuffer(index, IID_PPV_ARGS(&backBuffers_[index])),
                      "Get back buffer");
        device_.native().CreateRenderTargetView(backBuffers_[index].Get(), &viewDescription,
                                                {viewAddress(index)});
    }

    DXGI_SWAP_CHAIN_DESC1 description = {};
    throwIfFailed(swapChain_->GetDesc1(&description), "Get swap chain size");
    width_ = description.Width;
    height_ = description.Height;
}

std::size_t SwapChain::viewAddress(std::uint32_t bufferIndex) const {
    // The size of a descriptor depends on the GPU, so it has to be queried.
    const std::size_t viewSize =
        device_.native().GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    return viewHeap_->GetCPUDescriptorHandleForHeapStart().ptr + bufferIndex * viewSize;
}

RenderTarget SwapChain::currentBackBuffer() const {
    const std::uint32_t index = swapChain_->GetCurrentBackBufferIndex();
    return {.resource = backBuffers_[index].Get(),
            .viewAddress = viewAddress(index),
            .width = width_,
            .height = height_};
}

void SwapChain::present() {
    constexpr UINT waitForOneVerticalBlank = 1;
    throwIfFailed(swapChain_->Present(waitForOneVerticalBlank, 0), "Present");
}

void SwapChain::resizeToWindow() {
    // ResizeBuffers fails while anything still references the old buffers.
    for (ComPtr<ID3D12Resource>& backBuffer : backBuffers_) {
        backBuffer.Reset();
    }
    // Zeros and UNKNOWN mean: keep the count and format, take the size of the window.
    throwIfFailed(swapChain_->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0), "Resize swap chain");
    acquireBackBuffers();
}

} // namespace gpu
