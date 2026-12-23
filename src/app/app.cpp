#include "app/app.h"

#include <cstdio>
#include <exception>

namespace app {
namespace {

constexpr SIZE kInitialClientSize = {.cx = 1280, .cy = 720};

} // namespace

App::App(const std::filesystem::path& shaderDirectory)
    : window_(L"Normal mapping renderer", kInitialClientSize), queue_(device_),
      swapChain_(device_, queue_, window_.handle()), frames_(device_, queue_),
      renderer_(device_, shaderDirectory) {}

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
            resizeSwapChain();
        }
        renderFrame();
    }
}

void App::renderFrame() {
    gpu::CommandList& commandList = frames_.beginFrame();
    renderer_.draw(commandList, swapChain_.currentBackBuffer());
    frames_.submitFrame();
    swapChain_.present();
}

void App::resizeSwapChain() {
    queue_.waitUntilIdle();
    swapChain_.resizeToWindow();
}

} // namespace app
