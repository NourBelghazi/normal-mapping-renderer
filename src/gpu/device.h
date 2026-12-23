#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <wrl/client.h>

struct ID3D12Device;
struct IDXGIFactory6;

namespace gpu {

enum class Adapter : std::uint8_t {
    // The first GPU in the order of Windows. That can be the integrated one on low battery.
    HighPerformance,
    // Microsoft's software renderer: same image on every machine, no GPU required.
    Warp
};

// Owns the connection to the GPU. Must outlive every other gpu object.
class Device {
public:
    explicit Device(Adapter adapter);
    ~Device();
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&) = delete;
    Device& operator=(Device&&) = delete;

    [[nodiscard]] ID3D12Device& native() const { return *device_.Get(); }
    [[nodiscard]] IDXGIFactory6& factory() const { return *factory_.Get(); }

    [[nodiscard]] const std::string& adapterName() const { return adapterName_; }

    // Warnings and errors reported by the D3D12 debug layer. Always 0 in release builds.
    [[nodiscard]] std::uint32_t debugMessageCount() const { return debugMessageCount_; }

private:
    void createFactory();
    void createDevice(Adapter adapter);
    void listenToDebugMessages();

    // Written by the debug layer, possibly from a driver thread. Declared before the device so that
    // it is still alive while the device is being destroyed.
    std::atomic<std::uint32_t> debugMessageCount_ = 0;
    Microsoft::WRL::ComPtr<IDXGIFactory6> factory_;
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    std::string adapterName_;
};

} // namespace gpu
