#pragma once

#include <cstddef>

struct ID3D12Resource;

namespace gpu {

// Gives the CPU write access to an upload buffer for the lifetime of the object.
class MappedMemory {
public:
    explicit MappedMemory(ID3D12Resource& buffer);
    ~MappedMemory();
    MappedMemory(const MappedMemory&) = delete;
    MappedMemory& operator=(const MappedMemory&) = delete;
    MappedMemory(MappedMemory&&) = delete;
    MappedMemory& operator=(MappedMemory&&) = delete;

    [[nodiscard]] std::byte* data() const { return data_; }

private:
    ID3D12Resource& buffer_;
    std::byte* data_ = nullptr;
};

} // namespace gpu
