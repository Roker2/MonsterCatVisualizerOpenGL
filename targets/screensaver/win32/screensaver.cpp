// SPDX-License-Identifier: MIT

#include "screensaver.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <stdexcept>

#include "host/glfwHost.h"
#include "nativeWindow.h"
#include "settingsStorage.h"

namespace
{

/**
 * Workaround for drivers that automatically promote a monitor-sized
 * OpenGL window to exclusive fullscreen.
 */
constexpr int fullscreenWorkaroundPixels = 1;

constexpr double mouseMovementThreshold = 5.0;
constexpr int defaultWidth = 1280;
constexpr int defaultHeight = 720;

double initialCursorX{};
double initialCursorY{};

GLFWwindow* createWindow(GLFWwindow* sharedWindow)
{
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    return glfwCreateWindow(
        defaultWidth, defaultHeight,
        "MonsterCatVisualizer",
        nullptr, sharedWindow);
}

void configureWindow(GLFWwindow* window, HWND parent)
{
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    glfwShowWindow(window);
    ShowWindow(parent, SW_SHOW);

    const auto child = glfwGetWin32Window(window);
    SetFocus(child);
    if (GetFocus() != child)
        throw std::runtime_error("Failed to focus screensaver window");

    glfwGetCursorPos(window, &initialCursorX, &initialCursorY);

    glfwSetKeyCallback(window,
        [](GLFWwindow* window, int, int, int action, int)
        {
            if (action == GLFW_PRESS)
                glfwSetWindowShouldClose(window, GLFW_TRUE);
        });

    glfwSetMouseButtonCallback(window,
        [](GLFWwindow* window, int, int action, int)
        {
            if (action == GLFW_PRESS)
                glfwSetWindowShouldClose(window, GLFW_TRUE);
        });

    glfwSetScrollCallback(window,
        [](GLFWwindow* window, double, double)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        });

    glfwSetCursorPosCallback(window,
        [](GLFWwindow* window, double x, double y)
        {
            const double dx = x - initialCursorX;
            const double dy = y - initialCursorY;

            if (dx * dx + dy * dy >
                mouseMovementThreshold * mouseMovementThreshold)
            {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
        });

    glfwSetWindowFocusCallback(window,
        [](GLFWwindow* window, int focused)
        {
            if (!focused)
                glfwSetWindowShouldClose(window, GLFW_TRUE);
        });
}

void updatePreviewWindow(GLFWwindow* window, HWND parent)
{
    const auto child = glfwGetWin32Window(window);

    if (!IsWindow(parent) ||
        !IsWindow(child) ||
        GetAncestor(child, GA_PARENT) != parent)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return;
    }

    RECT parentRect{};
    RECT childRect{};

    if (!GetClientRect(parent, &parentRect) ||
        !GetClientRect(child, &childRect))
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        return;
    }

    const auto width = parentRect.right - parentRect.left;
    const auto height = parentRect.bottom - parentRect.top;

    if (width == childRect.right - childRect.left &&
        height == childRect.bottom - childRect.top)
    {
        return;
    }

    if (!SetWindowPos(
        child,
        nullptr,
        0, 0,
        width, height,
        SWP_NOZORDER | SWP_NOACTIVATE))
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

} // namespace

namespace monsterCatVisualizerOpenGL::screensaver
{

int runScreensaver()
{
    NativeWindow parent;
    monsterCatVisualizerOpenGL::host::GlfwHost host;

    return host.run(
        SettingsStorage::load().toConfig(),
        [&parent](GLFWwindow* sharedWindow)
        {
            // TODO: implement solution for several monitors
            POINT cursorPosition{};

            if (!GetCursorPos(&cursorPosition))
                cursorPosition = POINT{0, 0};

            const auto monitor = MonitorFromPoint(
                cursorPosition,
                MONITOR_DEFAULTTOPRIMARY);

            parent.create(monitor);
            return createWindow(sharedWindow);
        },
        [&parent](GLFWwindow* window)
        {
            embedWindow(
                glfwGetWin32Window(window), parent.getHandle(),
                fullscreenWorkaroundPixels);
            configureWindow(window, parent.getHandle());
        });
}

int runPreview(HWND parent)
{
    if (!parent || !IsWindow(parent))
        throw std::invalid_argument("Invalid preview parent window");

    monsterCatVisualizerOpenGL::host::GlfwHost host;

    return host.run(
        SettingsStorage::load().toConfig(),
        createWindow,
        [parent](GLFWwindow* window)
        {
            embedWindow(glfwGetWin32Window(window), parent);
            glfwShowWindow(window);
        },
        [parent](GLFWwindow* window)
        {
            updatePreviewWindow(window, parent);
        });
}

} // namespace monsterCatVisualizerOpenGL::screensaver
