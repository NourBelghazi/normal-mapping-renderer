#pragma once

#include "gpu/fence.h"

#include <cstdint>
#include <wrl/client.h>

struct ID3D12CommandQueue;

namespace gpu {

class CommandList;
class Device;

// Where recorded command lists are submitted for the GPU to execute, in order.
class CommandQueue {
public:
    explicit CommandQueue(const Device& device);
    ~CommandQueue();
    CommandQueue(const CommandQueue&) = delete;
    CommandQueue& operator=(const CommandQueue&) = delete;
    CommandQueue(CommandQueue&&) = delete;
    CommandQueue& operator=(CommandQueue&&) = delete;

    // Returns the fence value the GPU reaches once it has executed the list.
    [[nodiscard]] std::uint64_t submit(const CommandList& commandList);
    void waitFor(std::uint64_t fenceValue) { fence_.waitOnCpu(fenceValue); }
    void waitUntilIdle();

    [[nodiscard]] ID3D12CommandQueue& native() const { return *queue_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue_;
    Fence fence_;
};

} // namespace gpu
