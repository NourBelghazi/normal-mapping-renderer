#pragma once

#include "gpu/imgui_backend.h"
#include "gpu/render_target.h"
#include "renderer/view_settings.h"
#include "scene/scene.h"

#include <string>
#include <windows.h>

namespace app {

// What the user can change. Read by the application at each frame.
struct Controls {
    renderer::ViewSettings view;
    bool isLightMoving = true;
};

// Shown in the panel.
struct FrameStatistics {
    std::string gpuName;
    gpu::Extent resolution;
    double gpuMilliseconds = 0.0;
};

// Settings panel, split screen handle and mouse control of the camera.
class UserInterface {
public:
    UserInterface(HWND window, const gpu::Device& device, const gpu::CommandQueue& queue);

    // Reads the inputs, updates the controls and the scene, and prepares the drawing.
    void update(Controls& controls, scene::Scene& scene, const FrameStatistics& statistics);
    void draw(gpu::CommandList& commandList) { gpuBackend_.draw(commandList); }

private:
    // These make sure that ImGui is shut down in the opposite order of its initialization.
    struct Context {
        Context();
        ~Context();
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        Context(Context&&) = delete;
        Context& operator=(Context&&) = delete;
    };
    struct WindowBackend {
        explicit WindowBackend(HWND window);
        ~WindowBackend();
        WindowBackend(const WindowBackend&) = delete;
        WindowBackend& operator=(const WindowBackend&) = delete;
        WindowBackend(WindowBackend&&) = delete;
        WindowBackend& operator=(WindowBackend&&) = delete;
    };

    Context context_;
    WindowBackend windowBackend_;
    gpu::ImGuiBackend gpuBackend_;
};

} // namespace app
