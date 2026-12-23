#include "gpu/shader_program.h"

#include <format>
#include <fstream>
#include <stdexcept>

namespace gpu {
namespace {

std::vector<std::byte> readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::vector<std::byte> content(file ? std::filesystem::file_size(path) : 0);
    file.read(reinterpret_cast<char*>(content.data()),
              static_cast<std::streamsize>(content.size()));
    if (!file || content.empty()) {
        throw std::runtime_error(std::format("Read shader {} failed", path.string()));
    }
    return content;
}

} // namespace

ShaderProgram loadShaderProgram(const std::filesystem::path& directory, std::string_view name) {
    return {.vertex = readFile(directory / std::format("{}.vertex.cso", name)),
            .pixel = readFile(directory / std::format("{}.pixel.cso", name))};
}

} // namespace gpu
