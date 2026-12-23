#include "gpu/gpu_timer.h"

#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/error.h"
#include "gpu/resource_creation.h"

#include <d3d12.h>

namespace gpu {
namespace {

constexpr UINT kTimestampsPerFrame = 2;
constexpr UINT kTimestampCount = kTimestampsPerFrame * static_cast<UINT>(kFramesInFlight);
constexpr double kMillisecondsPerSecond = 1000.0;

UINT startQuery(std::size_t frameIndex) {
    return static_cast<UINT>(frameIndex) * kTimestampsPerFrame;
}

ResourceRequest requestResultBuffer() {
    return {.heapType = D3D12_HEAP_TYPE_READBACK,
            .description = describeBuffer(kTimestampCount * sizeof(UINT64)),
            .initialState = D3D12_RESOURCE_STATE_COPY_DEST};
}

} // namespace

GpuTimer::GpuTimer(const Device& device, const CommandQueue& queue)
    : results_(createCommittedResource(device, requestResultBuffer(), "timestamp results")) {
    const D3D12_QUERY_HEAP_DESC description = {.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP,
                                               .Count = kTimestampCount};
    throwIfFailed(device.native().CreateQueryHeap(&description, IID_PPV_ARGS(&queries_)),
                  "Create timestamp query heap");
    UINT64 ticksPerSecond = 0;
    throwIfFailed(queue.native().GetTimestampFrequency(&ticksPerSecond), "Get timestamp frequency");
    ticksPerMillisecond_ = static_cast<double>(ticksPerSecond) / kMillisecondsPerSecond;
}

GpuTimer::~GpuTimer() = default;

void GpuTimer::start(const Frame& frame) {
    // The scheduler has waited for the frame that last used this index, so its result is ready.
    if (hasResult_[frame.index]) {
        readResult(frame.index);
    }
    frame.commandList.native().EndQuery(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                                        startQuery(frame.index));
}

void GpuTimer::stop(const Frame& frame) {
    const UINT firstQuery = startQuery(frame.index);
    ID3D12GraphicsCommandList& list = frame.commandList.native();
    list.EndQuery(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery + 1);
    list.ResolveQueryData(queries_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, firstQuery,
                          kTimestampsPerFrame, &results_.native(), firstQuery * sizeof(UINT64));
    hasResult_[frame.index] = true;
}

void GpuTimer::readResult(std::size_t frameIndex) {
    const UINT firstQuery = startQuery(frameIndex);
    const D3D12_RANGE readRange = {.Begin = firstQuery * sizeof(UINT64),
                                   .End = (firstQuery + kTimestampsPerFrame) * sizeof(UINT64)};
    void* address = nullptr;
    throwIfFailed(results_.native().Map(0, &readRange, &address), "Map timestamp results");
    const UINT64* const timestamps = static_cast<const UINT64*>(address) + firstQuery;
    milliseconds_ = static_cast<double>(timestamps[1] - timestamps[0]) / ticksPerMillisecond_;
    constexpr D3D12_RANGE nothingWritten = {.Begin = 0, .End = 0};
    results_.native().Unmap(0, &nothingWritten);
}

} // namespace gpu
