#pragma once

#include "app/app.h"

#include <filesystem>

namespace app {

// Commands that run without a window, on the GPU that Windows prefers. Both return the number of messages
// reported by the D3D12 debug layer.

// Writes the pictures of the README to `outputDirectory`.
std::uint32_t captureShowcase(const DataDirectories& directories,
                              const std::filesystem::path& outputDirectory);

// Prints the GPU time of a frame with and without normal mapping.
std::uint32_t measurePerformance(const DataDirectories& directories);

} // namespace app
