#include "gpu/device.h"

#include "gpu/error.h"

#include <cstdio>
#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_6.h>
#include <filesystem>
#include <stdexcept>

using Microsoft::WRL::ComPtr;

namespace gpu {
namespace {

constexpr bool kDebugLayerEnabled = GPU_DEBUG_LAYER;
constexpr D3D_FEATURE_LEVEL kMinimumFeatureLevel = D3D_FEATURE_LEVEL_12_0;

void enableDebugLayer() {
    ComPtr<ID3D12Debug> debug;
    const HRESULT result = D3D12GetDebugInterface(IID_PPV_ARGS(&debug));
    if (result == DXGI_ERROR_SDK_COMPONENT_MISSING) {
        throw std::runtime_error(
            "The D3D12 debug layer is not installed. In an administrator PowerShell, run: "
            "Add-WindowsCapability -Online -Name \"Tools.Graphics.DirectX~~~~0.0.1.0\", then "
            "restart Windows");
    }
    throwIfFailed(result, "Get D3D12 debug interface");
    debug->EnableDebugLayer();
}

// The signature is imposed by D3D12.
// NOLINTNEXTLINE(readability-function-size)
void CALLBACK reportDebugMessage(D3D12_MESSAGE_CATEGORY /*category*/,
                                 D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID /*id*/,
                                 LPCSTR description, void* messageCount) {
    const bool isInformational =
        severity == D3D12_MESSAGE_SEVERITY_INFO || severity == D3D12_MESSAGE_SEVERITY_MESSAGE;
    if (isInformational) {
        return;
    }
    ++*static_cast<std::atomic<std::uint32_t>*>(messageCount);
    std::fprintf(stderr, "[D3D12] %s\n", description);
}

ComPtr<IDXGIAdapter1> findAdapter(IDXGIFactory6& factory, Adapter adapter) {
    ComPtr<IDXGIAdapter1> result;
    if (adapter == Adapter::Warp) {
        throwIfFailed(factory.EnumWarpAdapter(IID_PPV_ARGS(&result)), "Find the WARP adapter");
        return result;
    }
    throwIfFailed(factory.EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                     IID_PPV_ARGS(&result)),
                  "Find a high-performance GPU");
    return result;
}

} // namespace

Device::Device(Adapter adapter) {
    // The debug layer only watches devices created after it is enabled.
    if constexpr (kDebugLayerEnabled) {
        enableDebugLayer();
    }
    createFactory();
    createDevice(adapter);
    if constexpr (kDebugLayerEnabled) {
        listenToDebugMessages();
    }
}

Device::~Device() = default;

void Device::createFactory() {
    throwIfFailed(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory_)), "Create DXGI factory");
}

void Device::createDevice(Adapter adapter) {
    const ComPtr<IDXGIAdapter1> nativeAdapter = findAdapter(*factory_.Get(), adapter);
    throwIfFailed(
        D3D12CreateDevice(nativeAdapter.Get(), kMinimumFeatureLevel, IID_PPV_ARGS(&device_)),
        "Create D3D12 device");

    DXGI_ADAPTER_DESC1 description = {};
    throwIfFailed(nativeAdapter->GetDesc1(&description), "Get the name of the GPU");
    adapterName_ = std::filesystem::path(description.Description).string();
}

void Device::listenToDebugMessages() {
    ComPtr<ID3D12InfoQueue1> infoQueue;
    throwIfFailed(device_.As(&infoQueue), "Query the debug message queue");
    DWORD callbackCookie = 0;
    throwIfFailed(infoQueue->RegisterMessageCallback(reportDebugMessage,
                                                     D3D12_MESSAGE_CALLBACK_FLAG_NONE,
                                                     &debugMessageCount_, &callbackCookie),
                  "Register the debug message callback");
}

} // namespace gpu
