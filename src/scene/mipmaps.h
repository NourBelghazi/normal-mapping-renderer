#pragma once

#include "scene/image.h"

#include <vector>

namespace scene {

// Each level halves the previous one, down to 1x1. The first level is the image itself.

// For sRGB colors: averages light, not encoded values, so that distant surfaces do not darken.
[[nodiscard]] std::vector<Image> buildColorMipChain(const Image& image);

// For tangent-space normals: averages directions, then restores their unit length.
[[nodiscard]] std::vector<Image> buildNormalMipChain(const Image& image);

} // namespace scene
