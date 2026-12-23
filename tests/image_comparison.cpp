#include "image_comparison.h"

#include <cstdlib>

namespace tests {
namespace {

constexpr int kChannelTolerance = 6;

bool isPixelDifferent(const scene::Image& a, const scene::Image& b, std::size_t firstChannel) {
    for (std::size_t channel = firstChannel; channel < firstChannel + scene::kChannelCount;
         ++channel) {
        if (std::abs(int{a.rgba[channel]} - int{b.rgba[channel]}) > kChannelTolerance) {
            return true;
        }
    }
    return false;
}

} // namespace

double differingFraction(const scene::Image& actual, const scene::Image& expected) {
    if (actual.width != expected.width || actual.height != expected.height) {
        return 1.0;
    }
    std::size_t differentCount = 0;
    for (std::size_t channel = 0; channel < actual.rgba.size(); channel += scene::kChannelCount) {
        differentCount += isPixelDifferent(actual, expected, channel) ? 1 : 0;
    }
    return static_cast<double>(differentCount * scene::kChannelCount) /
           static_cast<double>(actual.rgba.size());
}

} // namespace tests
