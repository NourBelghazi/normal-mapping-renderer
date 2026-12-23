#include "gpu/command_queue.h"

#include "gpu/command_list.h"
#include "gpu/device.h"
#include "gpu/error.h"

#include <d3d12.h>

namespace gpu {

CommandQueue::CommandQueue(const Device& device) : fence_(device) {
    const D3D12_COMMAND_QUEUE_DESC description = {.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
    throwIfFailed(device.native().CreateCommandQueue(&description, IID_PPV_ARGS(&queue_)),
                  "Create command queue");
}

CommandQueue::~CommandQueue() = default;

std::uint64_t CommandQueue::submit(const CommandList& commandList) {
    ID3D12CommandList* const nativeList = &commandList.native();
    queue_->ExecuteCommandLists(1, &nativeList);
    return fence_.signalFrom(*queue_.Get());
}

void CommandQueue::waitUntilIdle() {
    fence_.waitOnCpu(fence_.signalFrom(*queue_.Get()));
}

} // namespace gpu
