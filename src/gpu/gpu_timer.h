#pragma once

#include "gpu/frame_scheduler.h"
#include "gpu/resource.h"

#include <array>
#include <cstdint>
#include <wrl/client.h>

struct ID3D12QueryHeap;

namespace gpu {

class CommandQueue;
class Device;

// Measures how long the GPU takes to run the commands recorded between start() and stop().
class GpuTimer {
public:
    GpuTimer(const Device& device, const CommandQueue& queue);
    ~GpuTimer();
    GpuTimer(const GpuTimer&) = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;
    GpuTimer(GpuTimer&&) = delete;
    GpuTimer& operator=(GpuTimer&&) = delete;

    void start(const Frame& frame);
    void stop(const Frame& frame);

    // Latest available result. It is kFramesInFlight frames old: reading a newer one would mean
    // waiting for the GPU. Zero until then.
    [[nodiscard]] double milliseconds() const { return milliseconds_; }

private:
    void readResult(std::size_t frameIndex);

    double ticksPerMillisecond_ = 0.0;
    double milliseconds_ = 0.0;
    std::array<bool, kFramesInFlight> hasResult_ = {};
    Resource results_;
    Microsoft::WRL::ComPtr<ID3D12QueryHeap> queries_;
};

} // namespace gpu
