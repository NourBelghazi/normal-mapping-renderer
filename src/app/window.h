#pragma once

#include <windows.h>

namespace app {

// A resizable Win32 window. Its address must not change: Windows keeps a pointer to it.
class Window {
public:
    Window(const wchar_t* title, SIZE clientSize);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    // Handles pending events. Returns false once the user has closed the window.
    [[nodiscard]] bool processEvents();

    // True once after each change of size.
    [[nodiscard]] bool consumeResize();

    [[nodiscard]] bool isMinimized() const { return IsIconic(handle_) != FALSE; }
    [[nodiscard]] HWND handle() const { return handle_; }

private:
    static LRESULT CALLBACK handleMessage(HWND handle, UINT message, WPARAM wParam, LPARAM lParam);

    HWND handle_ = nullptr;
    bool wasResized_ = false;
};

} // namespace app
