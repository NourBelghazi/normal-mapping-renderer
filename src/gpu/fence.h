#pragma once

#include <cstdint>
#include <memory>
#include <wrl/client.h>

struct ID3D12CommandQueue;
struct ID3D12Fence;

namespace gpu {

class Device;

// A counter that the GPU raises when it reaches a given point of its queue.
class Fence {
public:
    explicit Fence(const Device& device);
    ~Fence();
    Fence(const Fence&) = delete;
    Fence& operator=(const Fence&) = delete;
    Fence(Fence&&) = delete;
    Fence& operator=(Fence&&) = delete;

    // Asks the GPU to raise the counter once all work already in the queue is done.
    // Returns the value to wait for.
    [[nodiscard]] std::uint64_t signalFrom(ID3D12CommandQueue& queue);

    // Blocks the CPU until the GPU has reached the value. Returns at once if it already has.
    void waitOnCpu(std::uint64_t value);

private:
    struct EventCloser {
        void operator()(void* event) const noexcept;
    };

    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    // Win32 event, auto-reset: it becomes unsignaled again as soon as one wait has returned.
    std::unique_ptr<void, EventCloser> reachedEvent_;
    std::uint64_t lastSignaledValue_ = 0;
};

} // namespace gpu
