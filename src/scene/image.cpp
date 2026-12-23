#include "scene/image.h"

#include <format>
#include <memory>
#include <stb_image.h>
#include <stb_image_write.h>
#include <stdexcept>

namespace scene {

Image loadImage(const std::filesystem::path& path) {
    int width = 0;
    int height = 0;
    int fileChannelCount = 0;
    const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
        stbi_load(path.string().c_str(), &width, &height, &fileChannelCount,
                  static_cast<int>(kChannelCount)),
        &stbi_image_free);
    if (!pixels) {
        throw std::runtime_error(
            std::format("Load image {} failed: {}", path.string(), stbi_failure_reason()));
    }

    Image image = {.width = static_cast<std::uint32_t>(width),
                   .height = static_cast<std::uint32_t>(height)};
    const std::size_t byteCount = std::size_t{image.width} * image.height * kChannelCount;
    image.rgba.assign(pixels.get(), pixels.get() + byteCount);
    return image;
}

void savePng(const Image& image, const std::filesystem::path& path) {
    const int width = static_cast<int>(image.width);
    const int rowByteCount = width * static_cast<int>(kChannelCount);
    if (stbi_write_png(path.string().c_str(), width, static_cast<int>(image.height),
                       static_cast<int>(kChannelCount), image.rgba.data(), rowByteCount) == 0) {
        throw std::runtime_error(std::format("Write image {} failed", path.string()));
    }
}

} // namespace scene
