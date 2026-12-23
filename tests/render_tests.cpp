#include "gpu/device.h"
#include "image_comparison.h"
#include "renderer/headless_renderer.h"

#include <doctest/doctest.h>
#include <filesystem>
#include <string>

namespace {

constexpr gpu::Extent kImageSize = {.width = 640, .height = 360};
constexpr double kMaxDifferingFraction = 0.001;
constexpr renderer::ViewSettings kWithoutNormalMapping = {.splitPosition = 1.0F};
constexpr renderer::ViewSettings kWithNormalMapping = {.splitPosition = 0.0F};

scene::Image renderOnWarp(const scene::Scene& scene, const renderer::ViewSettings& settings) {
    // WARP gives the same image whatever the GPU and driver of the machine.
    const gpu::Device device(gpu::Adapter::Warp);
    renderer::HeadlessRenderer renderer(
        device, {.scene = scene, .shaderDirectory = SHADER_DIRECTORY, .targetSize = kImageSize});
    const scene::Image image = renderer.render({.scene = scene, .settings = settings});
    CHECK(device.debugMessageCount() == 0);
    return image;
}

double differenceFromReference(const scene::Image& image, const std::string& name) {
    // Kept on disk so that a failure can be looked at.
    std::filesystem::create_directories(OUTPUT_DIRECTORY);
    scene::savePng(image, std::filesystem::path(OUTPUT_DIRECTORY) / name);
    return tests::differingFraction(
        image, scene::loadImage(std::filesystem::path(REFERENCE_DIRECTORY) / name));
}

void invertGreenChannels(scene::Scene& scene) {
    for (scene::Object& object : scene.objects) {
        std::vector<std::uint8_t>& rgba = object.model.material.normal.rgba;
        for (std::size_t green = 1; green < rgba.size(); green += scene::kChannelCount) {
            rgba[green] = static_cast<std::uint8_t>(UINT8_MAX - rgba[green]);
        }
    }
}

} // namespace

TEST_SUITE("render") {
    TEST_CASE("without normal mapping") {
        const scene::Scene scene = scene::loadShowcaseScene(ASSET_DIRECTORY);
        CHECK(differenceFromReference(renderOnWarp(scene, kWithoutNormalMapping),
                                      "without_normal_mapping.png") < kMaxDifferingFraction);
    }

    TEST_CASE("with normal mapping") {
        const scene::Scene scene = scene::loadShowcaseScene(ASSET_DIRECTORY);
        CHECK(differenceFromReference(renderOnWarp(scene, kWithNormalMapping),
                                      "with_normal_mapping.png") < kMaxDifferingFraction);
    }

    TEST_CASE("an inverted green channel is detected") {
        // Such a mistake looks plausible, so this proves that the reference image catches it.
        scene::Scene scene = scene::loadShowcaseScene(ASSET_DIRECTORY);
        invertGreenChannels(scene);
        const scene::Image image = renderOnWarp(scene, kWithNormalMapping);
        const scene::Image reference = scene::loadImage(std::filesystem::path(REFERENCE_DIRECTORY) /
                                                        "with_normal_mapping.png");
        constexpr double clearlyVisible = 0.1;
        CHECK(tests::differingFraction(image, reference) > clearlyVisible);
    }
}
