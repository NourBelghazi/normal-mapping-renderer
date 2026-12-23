#include "scene/mipmaps.h"

#include <DirectXMath.h>
#include <algorithm>
#include <array>
#include <cmath>

using namespace DirectX;

namespace scene {
namespace {

constexpr float kMaxChannelValue = 255.0F;
constexpr std::size_t kChannelValueCount = 256;
constexpr std::size_t kColorChannelCount = 3;

using Texel = std::array<std::uint8_t, kChannelCount>;
using TexelBlock = std::array<Texel, 4>;
using AverageBlock = Texel (*)(const TexelBlock&);

std::uint8_t toChannel(float unitValue) {
    return static_cast<std::uint8_t>(std::lround(unitValue * kMaxChannelValue));
}

// The numbers are those of the standard, which does not name them.
// NOLINTBEGIN(readability-magic-numbers)
// sRGB transfer functions: IEC 61966-2-1, also given in
// https://registry.khronos.org/DataFormat/specs/1.3/dataformat.1.3.html#TRANSFER_SRGB
float srgbToLinear(float encoded) {
    constexpr float linearSegmentEnd = 0.04045F;
    return encoded <= linearSegmentEnd ? encoded / 12.92F
                                       : std::pow((encoded + 0.055F) / 1.055F, 2.4F);
}

float linearToSrgb(float linear) {
    constexpr float linearSegmentEnd = 0.0031308F;
    return linear <= linearSegmentEnd ? linear * 12.92F
                                      : 1.055F * std::pow(linear, 1.0F / 2.4F) - 0.055F;
}
// NOLINTEND(readability-magic-numbers)

std::array<float, kChannelValueCount> makeLinearValueTable() {
    std::array<float, kChannelValueCount> table = {};
    for (std::size_t value = 0; value < table.size(); ++value) {
        table[value] = srgbToLinear(static_cast<float>(value) / kMaxChannelValue);
    }
    return table;
}

Texel averageColors(const TexelBlock& block) {
    static const std::array<float, kChannelValueCount> linearValues = makeLinearValueTable();
    Texel average = {};
    for (std::size_t channel = 0; channel < kColorChannelCount; ++channel) {
        float sum = 0.0F;
        for (const Texel& texel : block) {
            sum += linearValues[texel[channel]];
        }
        average[channel] = toChannel(linearToSrgb(sum / static_cast<float>(block.size())));
    }
    // Every material is opaque.
    average.back() = UINT8_MAX;
    return average;
}

XMVECTOR decodeNormal(const Texel& texel) {
    const XMVECTOR unitRange = XMVectorSet(texel[0], texel[1], texel[2], 0.0F) / kMaxChannelValue;
    return unitRange * 2.0F - XMVectorSet(1.0F, 1.0F, 1.0F, 0.0F);
}

Texel encodeNormal(FXMVECTOR normal) {
    XMFLOAT3 unitRange = {};
    XMStoreFloat3(&unitRange, normal * 0.5F + XMVectorReplicate(0.5F));
    return {toChannel(unitRange.x), toChannel(unitRange.y), toChannel(unitRange.z), UINT8_MAX};
}

Texel averageNormals(const TexelBlock& block) {
    XMVECTOR sum = XMVectorZero();
    for (const Texel& texel : block) {
        sum += decodeNormal(texel);
    }
    // Opposite normals cancel out: fall back to the unperturbed surface.
    constexpr float smallestUsableLength = 1e-3F;
    if (XMVectorGetX(XMVector3Length(sum)) < smallestUsableLength) {
        return encodeNormal(XMVectorSet(0.0F, 0.0F, 1.0F, 0.0F));
    }
    return encodeNormal(XMVector3Normalize(sum));
}

Texel readTexel(const Image& image, std::uint32_t x, std::uint32_t y) {
    // Clamping handles levels that are one texel wide or high.
    const std::size_t column = std::min(x, image.width - 1);
    const std::size_t row = std::min(y, image.height - 1);
    Texel texel = {};
    std::copy_n(image.rgba.begin() +
                    static_cast<std::ptrdiff_t>((row * image.width + column) * kChannelCount),
                kChannelCount, texel.begin());
    return texel;
}

Image halveImage(const Image& source, AverageBlock average) {
    Image result = {.width = std::max(source.width / 2, 1U),
                    .height = std::max(source.height / 2, 1U)};
    result.rgba.reserve(std::size_t{result.width} * result.height * kChannelCount);
    for (std::uint32_t y = 0; y < result.height; ++y) {
        for (std::uint32_t x = 0; x < result.width; ++x) {
            const Texel texel = average(
                {readTexel(source, 2 * x, 2 * y), readTexel(source, 2 * x + 1, 2 * y),
                 readTexel(source, 2 * x, 2 * y + 1), readTexel(source, 2 * x + 1, 2 * y + 1)});
            result.rgba.insert(result.rgba.end(), texel.begin(), texel.end());
        }
    }
    return result;
}

std::vector<Image> buildMipChain(const Image& image, AverageBlock average) {
    std::vector<Image> levels = {image};
    while (levels.back().width > 1 || levels.back().height > 1) {
        levels.push_back(halveImage(levels.back(), average));
    }
    return levels;
}

} // namespace

std::vector<Image> buildColorMipChain(const Image& image) {
    return buildMipChain(image, averageColors);
}

std::vector<Image> buildNormalMipChain(const Image& image) {
    return buildMipChain(image, averageNormals);
}

} // namespace scene
