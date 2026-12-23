#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace gpu {

using ShaderBytecode = std::vector<std::byte>;

// Reads a shader compiled by DXC at build time.
[[nodiscard]] ShaderBytecode loadShader(const std::filesystem::path& path);

} // namespace gpu
