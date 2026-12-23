#include "app/window.h"

#include <imgui_impl_win32.h>
#include <stdexcept>
#include <utility>

// ImGui leaves this declaration to its users, to keep windows.h out of its headers.
// NOLINTNEXTLINE(readability-identifier-naming)
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message,
                                                             WPARAM wParam, LPARAM lParam);

namespace app {
namespace {

constexpr const wchar_t* kWindowClassName = L"RendererWindow";

void registerWindowClass(WNDPROC messageHandler) {
    const WNDCLASSEXW windowClass = {.cbSize = sizeof(WNDCLASSEXW),
                                     .lpfnWndProc = messageHandler,
                                     .hInstance = GetModuleHandleW(nullptr),
                                     .hCursor = LoadCursorW(nullptr, IDC_ARROW),
                                     .lpszClassName = kWindowClassName};
    if (RegisterClassExW(&windowClass) == 0) {
        throw std::runtime_error("Register window class failed");
    }
}

} // namespace

Window::Window(const wchar_t* title, SIZE clientSize) {
    registerWindowClass(handleMessage);

    RECT bounds = {.right = clientSize.cx, .bottom = clientSize.cy};
    AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE);
    handle_ = CreateWindowExW(0, kWindowClassName, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                              CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top,
                              nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (handle_ == nullptr) {
        throw std::runtime_error("Create window failed");
    }
    SetWindowLongPtrW(handle_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    ShowWindow(handle_, SW_SHOWDEFAULT);
}

Window::~Window() {
    SetWindowLongPtrW(handle_, GWLP_USERDATA, 0);
    DestroyWindow(handle_);
    UnregisterClassW(kWindowClassName, GetModuleHandleW(nullptr));
}

bool Window::processEvents() {
    MSG message = {};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        if (message.message == WM_QUIT) {
            return false;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return true;
}

bool Window::consumeResize() {
    return std::exchange(wasResized_, false);
}

// The signature is imposed by Win32.
// NOLINTNEXTLINE(readability-function-size)
LRESULT CALLBACK Window::handleMessage(HWND handle, UINT message, WPARAM wParam, LPARAM lParam) {
    // Does nothing until the user interface exists.
    if (ImGui_ImplWin32_WndProcHandler(handle, message, wParam, lParam) != 0) {
        return 0;
    }
    // Null until the constructor has attached the object. Win32 stores it as an integer.
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    auto* const window = reinterpret_cast<Window*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
    if (window != nullptr && message == WM_SIZE) {
        window->wasResized_ = true;
        return 0;
    }
    if (message == WM_CLOSE) {
        // The window itself is destroyed by ~Window, once the GPU no longer uses it.
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(handle, message, wParam, lParam);
}

} // namespace app
