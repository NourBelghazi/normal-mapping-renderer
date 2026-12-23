#pragma once

#include "scene/image.h"

namespace tests {

// Fraction of the pixels, from 0 to 1, in which a channel differs by more than rounding and
// compiler differences explain. Images of different sizes differ entirely.
[[nodiscard]] double differingFraction(const scene::Image& actual, const scene::Image& expected);

} // namespace tests
