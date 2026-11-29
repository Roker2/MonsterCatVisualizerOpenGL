// SPDX-License-Identifier: MIT

#include "nativeWindow.h"

#include <stdexcept>
#include <system_error>

namespace
{

LRESULT CALLBACK parentWindowProc(
    HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_CLOSE)
    {
        if (HWND child = GetWindow(window, GW_CHILD))
            PostMessageW(child, WM_CLOSE, 0, 0);

        return 0;
    }

    return DefWindowProcW(window, message, wParam, lParam);
}

[[noreturn]] void throwSystemError(
    const char* message,
    DWORD error = GetLastError())
{
    throw std::system_error(
        static_cast<int>(error),
        std::system_category(),
        message);
}

template <typename F>
auto callWinApiWithZeroCheck(F&& func, const char* message)
{
    SetLastError(ERROR_SUCCESS);

    const auto result = func();

    if (!result)
    {
        const auto error = GetLastError();
        if (error != ERROR_SUCCESS)
            throwSystemError(message, error);
    }

    return result;
}

LONG_PTR getWindowStyle(HWND window, int index)
{
    return callWinApiWithZeroCheck(
        [&]() { return GetWindowLongPtrW(window, index); },
        "GetWindowLongPtrW failed");
}

void setWindowStyle(HWND window, int index, LONG_PTR style)
{
    callWinApiWithZeroCheck(
        [&]() { return SetWindowLongPtrW(window, index, style); },
        "SetWindowLongPtrW failed");
}

void setParentWindow(HWND child, HWND parent)
{
    SetLastError(ERROR_SUCCESS);

    const auto previousParent = SetParent(child, parent);
    const auto error = previousParent
        ? ERROR_SUCCESS
        : GetLastError();

    if (GetAncestor(child, GA_PARENT) != parent)
    {
        if (error != ERROR_SUCCESS)
            throwSystemError("SetParent failed", error);

        throw std::runtime_error("SetParent failed");
    }
}

} // namespace

namespace monsterCatVisualizerOpenGL::screensaver
{

NativeWindow::~NativeWindow()
{
    if (m_handle)
        DestroyWindow(m_handle);
}

void NativeWindow::create(HMONITOR monitor)
{
    if (!monitor)
        throw std::invalid_argument("Invalid monitor handle");

    if (m_handle)
        throw std::logic_error("NativeWindow already created");

    constexpr auto className = L"MonsterCatVisualizerParent";

    const auto instance = GetModuleHandleW(nullptr);
    if (!instance)
    {
        throwSystemError("GetModuleHandleW failed");
    }

    static const ATOM registeredClass = [instance, className]()
    {
        const auto brush = GetStockObject(BLACK_BRUSH);
        if (!brush)
            throw std::runtime_error("GetStockObject failed");

        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = parentWindowProc;
        windowClass.hInstance = instance;
        windowClass.lpszClassName = className;
        windowClass.hbrBackground = reinterpret_cast<HBRUSH>(brush);

        const auto atom = RegisterClassW(&windowClass);
        if (!atom)
        {
            throwSystemError("RegisterClassW failed");
        }

        return atom;
    }();
    (void)registeredClass;

    MONITORINFO monitorInfo{};
    monitorInfo.cbSize = sizeof(monitorInfo);

    if (!GetMonitorInfoW(monitor, &monitorInfo))
        throw std::runtime_error("GetMonitorInfoW failed");

    const auto& rect = monitorInfo.rcMonitor;

    auto parent = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        className,
        L"MonsterCatVisualizer",
        WS_POPUP | WS_CLIPCHILDREN,
        rect.left,
        rect.top,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        instance,
        nullptr);

    if (!parent)
    {
        throwSystemError("CreateWindowExW failed");
    }

    m_handle = parent;
}

void embedWindow(HWND child, HWND parent, int extraHeight)
{
    if (!child || !parent || child == parent)
        throw std::invalid_argument("Invalid window handles");

    auto style = getWindowStyle(child, GWL_STYLE);
    style &= ~WS_POPUP;
    style |= WS_CHILD;

    setWindowStyle(child, GWL_STYLE, style);

    auto exStyle = getWindowStyle(child, GWL_EXSTYLE);
    exStyle &= ~WS_EX_APPWINDOW;

    setWindowStyle(child, GWL_EXSTYLE, exStyle);

    setParentWindow(child, parent);

    RECT rect{};

    if (!GetClientRect(parent, &rect))
    {
        throwSystemError("GetClientRect failed");
    }

    if (!SetWindowPos(
        child,
        nullptr,
        0, 0,
        rect.right - rect.left,
        rect.bottom - rect.top + extraHeight,
        SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED))
    {
        throwSystemError("SetWindowPos failed");
    }
}

} // namespace monsterCatVisualizerOpenGL::screensaver
