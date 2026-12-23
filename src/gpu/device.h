#pragma once

#include <atomic>
#include <cstdint>
#include <wrl/client.h>

struct ID3D12Device;
struct IDXGIFactory6;

namespace gpu {

// Owns the connection to the GPU. Must outlive every other gpu object.
class Device {
public:
    Device();
    ~Device();
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&) = delete;
    Device& operator=(Device&&) = delete;

    [[nodiscard]] ID3D12Device& native() const { return *device_.Get(); }
    [[nodiscard]] IDXGIFactory6& factory() const { return *factory_.Get(); }

    // Warnings and errors reported by the D3D12 debug layer. Always 0 in release builds.
    [[nodiscard]] std::uint32_t debugMessageCount() const { return debugMessageCount_; }

private:
    void createFactory();
    void createDevice();
    void listenToDebugMessages();

    // Written by the debug layer, possibly from a driver thread. Declared before the device so that
    // it is still alive while the device is being destroyed.
    std::atomic<std::uint32_t> debugMessageCount_ = 0;
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
};

} // namespace gpu
