// SPDX-License-Identifier: MIT

#pragma once

#include <functional>
#include <memory>

#include "utils/animationClock.h"
#include "utils/viewportState.h"
#include "utils/animationFactory.h"
#include "rendering/openGLRenderer.h"

struct GLFWwindow;

namespace monsterCatVisualizerOpenGL::host
{

/**
 * Owns a GLFW window and its rendering resources.
 * Create and destroy the window on the main thread.
 * Initialize, render and release GL resources on the render thread.
 */
class RenderTarget
{
public:
    using ViewportSize = monsterCatVisualizer::utils::ViewportSize;
    using ViewportState = monsterCatVisualizer::utils::ViewportState;
    using ViewportStatePtr = std::shared_ptr<ViewportState>;
    using TimeSample = monsterCatVisualizer::utils::AnimationClock::TimeSample;
    using RenderObjectCreationLayersStorage = utils::AnimationFactory::RenderObjectCreationLayersStorage;
    using CreateWindowFunc = std::function<GLFWwindow*(GLFWwindow*)>;
    using ConfigureWindowFunc = std::function<void(GLFWwindow*)>;

    explicit RenderTarget(ViewportStatePtr viewportState);
    ~RenderTarget();

    RenderTarget(const RenderTarget&) = delete;
    RenderTarget& operator=(const RenderTarget&) = delete;

    GLFWwindow* getWindow() const noexcept { return m_window; }
    void initializeWindow(const CreateWindowFunc& createWindow,
        const ConfigureWindowFunc& configureWindow,
        GLFWwindow* sharedWindow);

    void initializeRendering(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage);
    void deinitializeRendering();

    /** Returns true if a frame was rendered and presented. */
    bool renderFrame(const TimeSample& timeSample);

private:
    void makeContextCurrent();

    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
    void setFramebufferSize(int width, int height);

    GLFWwindow* m_window{};
    ViewportStatePtr m_viewportState;
    ViewportSize m_previousSize{-1, -1};
    std::unique_ptr<rendering::OpenGLRenderer> m_renderer;
};

} // namespace monsterCatVisualizerOpenGL::host
