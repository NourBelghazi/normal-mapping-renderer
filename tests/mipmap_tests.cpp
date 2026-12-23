#include "scene/mipmaps.h"

#include <doctest/doctest.h>

TEST_SUITE("mipmaps") {
    TEST_CASE("the chain halves each side down to 1x1") {
        const scene::Image image = {.width = 8, .height = 2, .rgba = std::vector<std::uint8_t>(64)};
        const std::vector<scene::Image> levels = scene::buildColorMipChain(image);
        REQUIRE(levels.size() == 4);
        CHECK(levels[1].width == 4);
        CHECK(levels[1].height == 1);
        CHECK(levels[3].width == 1);
        CHECK(levels[3].height == 1);
        CHECK(levels[3].rgba.size() == 4);
    }

    TEST_CASE("colors are averaged as light, not as encoded values") {
        const scene::Image blackAndWhite = {
            .width = 2, .height = 1, .rgba = {0, 0, 0, 255, 255, 255, 255, 255}};
        // Half the light of white is 188 in sRGB. Averaging the encoded values would give 128.
        CHECK(scene::buildColorMipChain(blackAndWhite).back().rgba[0] == 188);
    }

    TEST_CASE("averaged normals keep a unit length") {
        // Two normals tilted 45 degrees left and right average to a vertical one.
        const scene::Image tilted = {
            .width = 2, .height = 1, .rgba = {218, 128, 218, 255, 37, 128, 218, 255}};
        const std::vector<std::uint8_t> average = scene::buildNormalMipChain(tilted).back().rgba;
        CHECK(average[0] == doctest::Approx(128).epsilon(0.01));
        CHECK(average[2] == 255);
    }

    TEST_CASE("opposite normals fall back to the flat surface") {
        const scene::Image opposite = {
            .width = 2, .height = 1, .rgba = {255, 128, 128, 255, 0, 127, 127, 255}};
        CHECK(scene::buildNormalMipChain(opposite).back().rgba[2] == 255);
    }
}
