#pragma once

#include "gpu/command_list.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <wrl/client.h>

struct ID3D12CommandAllocator;

namespace gpu {

class CommandQueue;
class Device;

// Two frames let the CPU record one while the GPU draws the other. More would add input latency.
inline constexpr std::size_t kFramesInFlight = 2;

// What is needed to record one frame.
struct Frame {
    CommandList& commandList;
    // From 0 to kFramesInFlight - 1. The GPU no longer uses anything stored under this index.
    std::size_t index;
};

// Hands out a command list per frame, and recycles its memory only once the GPU is done with it.
class FrameScheduler {
public:
    // The queue must outlive the scheduler, and be idle when the scheduler is destroyed.
    FrameScheduler(const Device& device, CommandQueue& queue);
    ~FrameScheduler();
    FrameScheduler(const FrameScheduler&) = delete;
    FrameScheduler& operator=(const FrameScheduler&) = delete;
    FrameScheduler(FrameScheduler&&) = delete;
    FrameScheduler& operator=(FrameScheduler&&) = delete;

    // Waits for the GPU if it is still using the memory of the frame about to be recorded.
    [[nodiscard]] Frame beginFrame();
    void submitFrame();

private:
    using CommandAllocator = Microsoft::WRL::ComPtr<ID3D12CommandAllocator>;

    [[nodiscard]] static std::array<CommandAllocator, kFramesInFlight>
    createAllocators(const Device& device);

    CommandQueue& queue_;
    std::array<CommandAllocator, kFramesInFlight> allocators_;
    std::array<std::uint64_t, kFramesInFlight> completionValues_ = {};
    std::size_t frameIndex_ = 0;
    CommandList commandList_;
};

} // namespace gpu
