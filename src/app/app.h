#pragma once

#include "app/window.h"
#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/frame_scheduler.h"
#include "gpu/swap_chain.h"
#include "renderer/triangle_renderer.h"

#include <cstdint>
#include <filesystem>

namespace app {

class App {
public:
    explicit App(const std::filesystem::path& shaderDirectory);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;
    App(App&&) = delete;
    App& operator=(App&&) = delete;

    // Returns when the user closes the window.
    void run();

    [[nodiscard]] std::uint32_t debugMessageCount() const { return device_.debugMessageCount(); }

private:
    void renderFrame();
    void resizeSwapChain();

    // Destroyed in reverse order, so each member may use the ones above it.
    Window window_;
    gpu::Device device_;
    gpu::CommandQueue queue_;
    gpu::SwapChain swapChain_;
    gpu::FrameScheduler frames_;
    renderer::TriangleRenderer renderer_;
};

} // namespace app
