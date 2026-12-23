#include "app/app.h"
#include "app/offline_commands.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string_view>
#include <windows.h>

namespace {

constexpr const char* kUsage = "Usage: renderer                       open the window\n"
                               "       renderer --capture <directory>  write the README pictures\n"
                               "       renderer --measure              print GPU times\n";

std::filesystem::path executableDirectory() {
    std::array<wchar_t, 1024> path = {};
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length == path.size()) {
        throw std::runtime_error("Locate the executable failed");
    }
    return std::filesystem::path(path.data()).parent_path();
}

std::uint32_t openWindow(const app::DataDirectories& directories) {
    // Without this, Windows stretches the image on high-DPI screens.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    app::App app(directories);
    app.run();
    return app.debugMessageCount();
}

// Returns the number of messages reported by the D3D12 debug layer.
std::uint32_t runCommand(std::span<char* const> arguments) {
    const std::filesystem::path directory = executableDirectory();
    const app::DataDirectories directories = {.shaders = directory / "shaders",
                                              .assets = directory / "assets"};
    if (arguments.empty()) {
        return openWindow(directories);
    }
    const std::string_view command = arguments.front();
    if (command == "--capture" && arguments.size() == 2) {
        return app::captureShowcase(directories, arguments.back());
    }
    if (command == "--measure" && arguments.size() == 1) {
        return app::measurePerformance(directories);
    }
    throw std::invalid_argument(kUsage);
}

} // namespace

int main(int argumentCount, char** arguments) {
    try {
        const std::span<char* const> allArguments(arguments,
                                                  static_cast<std::size_t>(argumentCount));
        return runCommand(allArguments.subspan(1)) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Fatal error: %s\n", error.what());
        return EXIT_FAILURE;
    }
}
