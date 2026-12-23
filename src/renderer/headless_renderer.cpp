#include "renderer/headless_renderer.h"

#include <cstdio>
#include <exception>

namespace renderer {

HeadlessRenderer::HeadlessRenderer(const gpu::Device& device, const SceneRendererSetup& setup)
    : size_(setup.targetSize), queue_(device), frames_(device, queue_),
      target_(device, setup.targetSize, kBackgroundColor), timer_(device, queue_),
      sceneRenderer_(device, queue_, setup) {}

HeadlessRenderer::~HeadlessRenderer() {
    // The GPU may still be using the resources about to be released.
    try {
        queue_.waitUntilIdle();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Wait for the GPU at shutdown: %s\n", error.what());
    }
}

scene::Image HeadlessRenderer::render(const DrawRequest& request) {
    const gpu::Frame frame = frames_.beginFrame();
    recordDraw(frame, request);
    target_.recordReadback(frame.commandList);
    frames_.submitFrame();
    queue_.waitUntilIdle();
    return {.width = size_.width, .height = size_.height, .rgba = target_.readPixels()};
}

std::vector<double> HeadlessRenderer::measureFrames(const DrawRequest& request,
                                                    std::size_t frameCount) {
    std::vector<double> durations;
    durations.reserve(frameCount);
    // The timer reports results kFramesInFlight frames late: the first ones belong to earlier work.
    for (std::size_t index = 0; index < frameCount + gpu::kFramesInFlight; ++index) {
        recordDraw(frames_.beginFrame(), request);
        frames_.submitFrame();
        if (index >= gpu::kFramesInFlight) {
            durations.push_back(timer_.milliseconds());
        }
    }
    return durations;
}

void HeadlessRenderer::recordDraw(const gpu::Frame& frame, const DrawRequest& request) {
    timer_.start(frame);
    sceneRenderer_.draw(frame, target_.renderTarget(), request);
    timer_.stop(frame);
}

} // namespace renderer
