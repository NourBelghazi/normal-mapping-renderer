#include "gpu/fence.h"

#include "gpu/device.h"
#include "gpu/error.h"

#include <d3d12.h>

namespace gpu {

Fence::Fence(const Device& device)
    : reachedEvent_(
          CreateEventW(nullptr, /*bManualReset=*/FALSE, /*bInitialState=*/FALSE, nullptr)) {
    if (!reachedEvent_) {
        throwIfFailed(HRESULT_FROM_WIN32(GetLastError()), "Create fence event");
    }
    throwIfFailed(device.native().CreateFence(lastSignaledValue_, D3D12_FENCE_FLAG_NONE,
                                              IID_PPV_ARGS(&fence_)),
                  "Create fence");
}

Fence::~Fence() = default;

std::uint64_t Fence::signalFrom(ID3D12CommandQueue& queue) {
    ++lastSignaledValue_;
    throwIfFailed(queue.Signal(fence_.Get(), lastSignaledValue_), "Signal fence");
    return lastSignaledValue_;
}

void Fence::waitOnCpu(std::uint64_t value) {
    if (fence_->GetCompletedValue() >= value) {
        return;
    }
    // If the GPU gets there between the check above and this call, the event is signaled at once,
    // so the wait below cannot miss it.
    throwIfFailed(fence_->SetEventOnCompletion(value, reachedEvent_.get()),
                  "Request fence completion event");
    if (WaitForSingleObject(reachedEvent_.get(), INFINITE) != WAIT_OBJECT_0) {
        throwIfFailed(HRESULT_FROM_WIN32(GetLastError()), "Wait for fence");
    }
}

void Fence::EventCloser::operator()(void* event) const noexcept {
    CloseHandle(event);
}

} // namespace gpu
