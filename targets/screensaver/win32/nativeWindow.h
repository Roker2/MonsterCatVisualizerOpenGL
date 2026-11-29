// SPDX-License-Identifier: MIT

#pragma once

#include <Windows.h>

namespace monsterCatVisualizerOpenGL::screensaver
{

class NativeWindow
{
public:
    NativeWindow() = default;
    ~NativeWindow();

    NativeWindow(const NativeWindow&) = delete;
    NativeWindow& operator=(const NativeWindow&) = delete;

    HWND getHandle() const noexcept { return m_handle; }
    void create(HMONITOR monitor);

private:
    HWND m_handle{};
};

// Does not take ownership of either window.
void embedWindow(HWND child, HWND parent, int extraHeight = 0);

} // namespace monsterCatVisualizerOpenGL::screensaver
