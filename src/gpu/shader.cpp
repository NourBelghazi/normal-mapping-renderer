#include "gpu/shader.h"

#include <format>
#include <fstream>
#include <stdexcept>

namespace gpu {

ShaderBytecode loadShader(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    ShaderBytecode bytecode(file ? std::filesystem::file_size(path) : 0);
    file.read(reinterpret_cast<char*>(bytecode.data()),
              static_cast<std::streamsize>(bytecode.size()));
    if (!file || bytecode.empty()) {
        throw std::runtime_error(std::format("Read shader {} failed", path.string()));
    }
    return bytecode;
}

} // namespace gpu
