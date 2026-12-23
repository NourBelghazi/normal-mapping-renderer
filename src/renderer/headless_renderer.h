#pragma once

#include "gpu/command_queue.h"
#include "gpu/frame_scheduler.h"
#include "gpu/gpu_timer.h"
#include "gpu/offscreen_target.h"
#include "renderer/scene_renderer.h"
#include "scene/image.h"

#include <cstddef>
#include <vector>

namespace renderer {

// Draws a scene to an image, without any window.
class HeadlessRenderer {
public:
    HeadlessRenderer(const gpu::Device& device, const SceneRendererSetup& setup);
    ~HeadlessRenderer();
    HeadlessRenderer(const HeadlessRenderer&) = delete;
    HeadlessRenderer& operator=(const HeadlessRenderer&) = delete;
    HeadlessRenderer(HeadlessRenderer&&) = delete;
    HeadlessRenderer& operator=(HeadlessRenderer&&) = delete;

    [[nodiscard]] scene::Image render(const DrawRequest& request);

    // Draws frames back to back and returns the GPU time of each, in milliseconds.
    [[nodiscard]] std::vector<double> measureFrames(const DrawRequest& request,
                                                    std::size_t frameCount);

private:
    void recordDraw(const gpu::Frame& frame, const DrawRequest& request);

    gpu::Extent size_;
    gpu::CommandQueue queue_;
    gpu::FrameScheduler frames_;
    gpu::OffscreenTarget target_;
    gpu::GpuTimer timer_;
    SceneRenderer sceneRenderer_;
};

} // namespace renderer
