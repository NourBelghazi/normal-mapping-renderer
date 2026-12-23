#include "gpu/mapped_memory.h"

#include "gpu/error.h"

#include <d3d12.h>

namespace gpu {

MappedMemory::MappedMemory(ID3D12Resource& buffer) : buffer_(buffer) {
    // An empty range tells the driver that the CPU will not read this memory.
    constexpr D3D12_RANGE nothingRead = {.Begin = 0, .End = 0};
    void* address = nullptr;
    throwIfFailed(buffer.Map(0, &nothingRead, &address), "Map upload buffer");
    data_ = static_cast<std::byte*>(address);
}

MappedMemory::~MappedMemory() {
    buffer_.Unmap(0, nullptr);
}

} // namespace gpu
