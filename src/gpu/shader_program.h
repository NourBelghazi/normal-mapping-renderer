#pragma once

#include <cstddef>
#include <filesystem>
#include <string_view>
#include <vector>

namespace gpu {

// Bytecode of the shaders of one pipeline, compiled by DXC at build time.
struct ShaderProgram {
    std::vector<std::byte> vertex;
    std::vector<std::byte> pixel;
};

// Loads <directory>/<name>.vertex.cso and <directory>/<name>.pixel.cso.
[[nodiscard]] ShaderProgram loadShaderProgram(const std::filesystem::path& directory,
                                              std::string_view name);

} // namespace gpu
