#include "app/app.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <windows.h>

namespace {

std::filesystem::path executableDirectory() {
    std::array<wchar_t, 1024> path = {};
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length == path.size()) {
        throw std::runtime_error("Locate the executable failed");
    }
    return std::filesystem::path(path.data()).parent_path();
}

int runApp() {
    // Without this, Windows stretches the image on high-DPI screens.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    app::App app(executableDirectory() / "shaders");
    app.run();
    return app.debugMessageCount() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

} // namespace

int main() {
    try {
        return runApp();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Fatal error: %s\n", error.what());
        return EXIT_FAILURE;
    }
}
