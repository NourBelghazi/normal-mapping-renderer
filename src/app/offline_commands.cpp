#include "app/offline_commands.h"

#include "renderer/headless_renderer.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <span>

namespace app {
namespace {

constexpr gpu::Extent kCaptureSize = {.width = 1280, .height = 720};
constexpr gpu::Extent kMeasurementSize = {.width = 1920, .height = 1080};
constexpr std::size_t kMeasuredFrameCount = 3000;
// Lets the GPU leave its power saving state before the measurement.
constexpr std::size_t kWarmUpFrameCount = 3000;
constexpr int kMeasurementRepetitions = 3;

constexpr renderer::ViewSettings kWithoutNormalMapping = {.splitPosition = 1.0F};
constexpr renderer::ViewSettings kWithNormalMapping = {.splitPosition = 0.0F};

struct Capture {
    const char* fileName;
    renderer::ViewSettings settings;
};

constexpr std::array<Capture, 5> kCaptures = {{
    {.fileName = "split.png", .settings = {}},
    {.fileName = "normals.png", .settings = {.surfaceView = renderer::SurfaceView::Normals}},
    {.fileName = "tangents.png", .settings = {.surfaceView = renderer::SurfaceView::Tangents}},
    {.fileName = "bitangents.png", .settings = {.surfaceView = renderer::SurfaceView::Bitangents}},
    {.fileName = "uvs.png", .settings = {.surfaceView = renderer::SurfaceView::Uvs}},
}};

// Taken closer to the helmet, where the relief is easier to see.
constexpr float kCloseUpDistanceFactor = 0.62F;
constexpr std::array<Capture, 2> kCloseUpCaptures = {{
    {.fileName = "before.png", .settings = kWithoutNormalMapping},
    {.fileName = "after.png", .settings = kWithNormalMapping},
}};

// `fraction` of the durations are shorter than the result: 0.5 gives the median.
double percentile(std::vector<double> durations, double fraction) {
    std::ranges::sort(durations);
    return durations[static_cast<std::size_t>(fraction *
                                              static_cast<double>(durations.size() - 1))];
}

void printDurations(const char* label, const std::vector<double>& durations) {
    constexpr double median = 0.5;
    constexpr double nearlyAll = 0.95;
    std::printf("%s median %.3f ms, 95th percentile %.3f ms\n", label,
                percentile(durations, median), percentile(durations, nearlyAll));
}

} // namespace

std::uint32_t captureShowcase(const DataDirectories& directories,
                              const std::filesystem::path& outputDirectory) {
    scene::Scene scene = scene::loadShowcaseScene(directories.assets);
    const gpu::Device device(gpu::Adapter::HighPerformance);
    renderer::HeadlessRenderer renderer(
        device,
        {.scene = scene, .shaderDirectory = directories.shaders, .targetSize = kCaptureSize});
    std::filesystem::create_directories(outputDirectory);
    const auto saveAll = [&](std::span<const Capture> captures) {
        for (const Capture& capture : captures) {
            scene::savePng(renderer.render({.scene = scene, .settings = capture.settings}),
                           outputDirectory / capture.fileName);
        }
    };
    saveAll(kCaptures);
    scene.camera.zoom(kCloseUpDistanceFactor);
    saveAll(kCloseUpCaptures);
    return device.debugMessageCount();
}

std::uint32_t measurePerformance(const DataDirectories& directories) {
    const scene::Scene scene = scene::loadShowcaseScene(directories.assets);
    const gpu::Device device(gpu::Adapter::HighPerformance);
    renderer::HeadlessRenderer renderer(
        device,
        {.scene = scene, .shaderDirectory = directories.shaders, .targetSize = kMeasurementSize});
    std::printf("%s, %u x %u, %zu frames per measurement\n", device.adapterName().c_str(),
                kMeasurementSize.width, kMeasurementSize.height, kMeasuredFrameCount);
    static_cast<void>(renderer.measureFrames({.scene = scene, .settings = kWithNormalMapping},
                                             kWarmUpFrameCount));
    // Alternating exposes any drift of the GPU clock between the two cases.
    for (int repetition = 0; repetition < kMeasurementRepetitions; ++repetition) {
        printDurations("Normal mapping off:",
                       renderer.measureFrames({.scene = scene, .settings = kWithoutNormalMapping},
                                              kMeasuredFrameCount));
        printDurations("Normal mapping on: ",
                       renderer.measureFrames({.scene = scene, .settings = kWithNormalMapping},
                                              kMeasuredFrameCount));
    }
    return device.debugMessageCount();
}

} // namespace app
