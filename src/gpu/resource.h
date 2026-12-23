#pragma once

#include <cstdint>
#include <wrl/client.h>

struct ID3D12Resource;

namespace gpu {

// Sole owner of a buffer or texture. The GPU must be done with it before it is destroyed.
class Resource {
public:
    explicit Resource(Microsoft::WRL::ComPtr<ID3D12Resource> resource);
    ~Resource();
    Resource(const Resource&) = delete;
    Resource& operator=(const Resource&) = delete;
    Resource(Resource&& other) noexcept;
    Resource& operator=(Resource&& other) noexcept;

    [[nodiscard]] ID3D12Resource& native() const { return *resource_.Get(); }

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
};

} // namespace gpu
