#pragma once

#include <string_view>
#include <windows.h>

namespace gpu {

// Throws std::runtime_error naming the operation that failed and the system's explanation.
void throwIfFailed(HRESULT result, std::string_view operation);

} // namespace gpu
