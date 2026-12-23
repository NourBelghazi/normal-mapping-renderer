#include "gpu/resource.h"

#include <d3d12.h>
#include <utility>

namespace gpu {

Resource::Resource(Microsoft::WRL::ComPtr<ID3D12Resource> resource)
    : resource_(std::move(resource)) {}

Resource::~Resource() = default;
Resource::Resource(Resource&& other) noexcept = default;
Resource& Resource::operator=(Resource&& other) noexcept = default;

} // namespace gpu
