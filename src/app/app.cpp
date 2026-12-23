#include "app/app.h"

#include <cstdio>
#include <exception>

namespace app {
namespace {

constexpr SIZE kInitialClientSize = {.cx = 1600, .cy = 900};

} // namespace

App::App(const DataDirectories& directories)
    : scene_(scene::loadShowcaseScene(directories.assets)),
      window_(L"Normal mapping renderer", kInitialClientSize),
      device_(gpu::Adapter::HighPerformance), queue_(device_),
      swapChain_(device_, queue_, window_.handle()), frames_(device_, queue_),
      timer_(device_, queue_), sceneRenderer_(device_, queue_,
                                              {.scene = scene_,
                                               .shaderDirectory = directories.shaders,
                                               .targetSize = swapChain_.currentBackBuffer().size}),
      interface_(window_.handle(), device_, queue_) {}

App::~App() {
    // The GPU may still be drawing with the resources about to be released.
    try {
        queue_.waitUntilIdle();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Wait for the GPU at shutdown: %s\n", error.what());
    }
}

void App::run() {
    while (window_.processEvents()) {
        if (window_.isMinimized()) {
            // There is nothing to draw to: sleep until the next event.
            WaitMessage();
            continue;
        }
        if (window_.consumeResize()) {
            resizeToWindow();
        }
        updateInterface();
        renderFrame();
    }
}

void App::updateInterface() {
    interface_.update(controls_, scene_,
                      {.gpuName = device_.adapterName(),
                       .resolution = swapChain_.currentBackBuffer().size,
                       .gpuMilliseconds = timer_.milliseconds()});
}

void App::renderFrame() {
    const gpu::Frame frame = frames_.beginFrame();
    const gpu::RenderTarget backBuffer = swapChain_.currentBackBuffer();
    frame.commandList.transition(*backBuffer.resource, gpu::ResourceState::Present,
                                 gpu::ResourceState::RenderTarget);

    timer_.start(frame);
    sceneRenderer_.draw(frame, backBuffer, {.scene = scene_, .settings = controls_.view});
    timer_.stop(frame);

    // Bound again without depth, which the pipeline of the interface does not use.
    frame.commandList.bindRenderTarget(backBuffer);
    interface_.draw(frame.commandList);

    frame.commandList.transition(*backBuffer.resource, gpu::ResourceState::RenderTarget,
                                 gpu::ResourceState::Present);
    frames_.submitFrame();
    swapChain_.present();
}

void App::resizeToWindow() {
    queue_.waitUntilIdle();
    swapChain_.resizeToWindow();
    sceneRenderer_.resize(swapChain_.currentBackBuffer().size);
}

} // namespace app
