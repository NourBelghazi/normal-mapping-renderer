#include "gpu/fence.h"

#include "gpu/device.h"
#include "gpu/error.h"

#include <d3d12.h>
#include <stdexcept>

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

void Fence::waitOnCpu([[maybe_unused]] std::uint64_t value) {
    // TODO(milestone 1).
    throw std::logic_error("Fence::waitOnCpu is not implemented yet");
}

void Fence::EventCloser::operator()(void* event) const noexcept {
    CloseHandle(event);
}

} // namespace gpu
