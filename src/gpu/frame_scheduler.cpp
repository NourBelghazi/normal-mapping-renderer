#include "gpu/frame_scheduler.h"

#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/error.h"

#include <d3d12.h>

namespace gpu {

FrameScheduler::FrameScheduler(const Device& device, CommandQueue& queue)
    : queue_(queue), allocators_(createAllocators(device)),
      commandList_(device, *allocators_.front().Get()) {}

FrameScheduler::~FrameScheduler() = default;

std::array<FrameScheduler::CommandAllocator, kFramesInFlight>
FrameScheduler::createAllocators(const Device& device) {
    std::array<CommandAllocator, kFramesInFlight> allocators;
    for (CommandAllocator& allocator : allocators) {
        throwIfFailed(device.native().CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                             IID_PPV_ARGS(&allocator)),
                      "Create command allocator");
    }
    return allocators;
}

Frame FrameScheduler::beginFrame() {
    // Resetting an allocator the GPU is still reading from would corrupt the frame being drawn.
    queue_.waitFor(completionValues_[frameIndex_]);

    ID3D12CommandAllocator& allocator = *allocators_[frameIndex_].Get();
    throwIfFailed(allocator.Reset(), "Reset command allocator");
    commandList_.beginRecording(allocator);
    return {.commandList = commandList_, .index = frameIndex_};
}

void FrameScheduler::submitFrame() {
    commandList_.endRecording();
    completionValues_[frameIndex_] = queue_.submit(commandList_);
    frameIndex_ = (frameIndex_ + 1) % kFramesInFlight;
}

} // namespace gpu
