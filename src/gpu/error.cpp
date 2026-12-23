#include "gpu/error.h"

#include <format>
#include <stdexcept>
#include <system_error>

namespace gpu {

void throwIfFailed(HRESULT result, std::string_view operation) {
    if (SUCCEEDED(result)) {
        return;
    }
    throw std::runtime_error(std::format("{} failed (0x{:08X}): {}", operation,
                                         static_cast<unsigned long>(result),
                                         std::system_category().message(result)));
}

} // namespace gpu
