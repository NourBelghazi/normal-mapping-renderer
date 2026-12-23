#pragma once

#include "app/user_interface.h"
#include "app/window.h"
#include "gpu/command_queue.h"
#include "gpu/device.h"
#include "gpu/frame_scheduler.h"
#include "gpu/gpu_timer.h"
#include "gpu/swap_chain.h"
#include "renderer/scene_renderer.h"
#include "scene/scene.h"

#include <cstdint>
#include <filesystem>

namespace app {

struct DataDirectories {
    std::filesystem::path shaders;
    std::filesystem::path assets;
};

// The interactive application.
class App {
public:
    explicit App(const DataDirectories& directories);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;
    App(App&&) = delete;
    App& operator=(App&&) = delete;

    // Returns when the user closes the window.
    void run();

    [[nodiscard]] std::uint32_t debugMessageCount() const { return device_.debugMessageCount(); }

private:
    void updateInterface();
    void renderFrame();
    void resizeToWindow();

    // Destroyed in reverse order, so each member may use the ones above it.
    scene::Scene scene_;
    Controls controls_;
    Window window_;
    gpu::Device device_;
    gpu::CommandQueue queue_;
    gpu::SwapChain swapChain_;
    gpu::FrameScheduler frames_;
    gpu::GpuTimer timer_;
    renderer::SceneRenderer sceneRenderer_;
    UserInterface interface_;
};

} // namespace app
