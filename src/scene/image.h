#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace scene {

inline constexpr std::size_t kChannelCount = 4;

// 8 bits per channel, RGBA, rows stored from top to bottom without padding.
struct Image {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::vector<std::uint8_t> rgba;
};

[[nodiscard]] Image loadImage(const std::filesystem::path& path);
void savePng(const Image& image, const std::filesystem::path& path);

} // namespace scene
