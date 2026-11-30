// SPDX-License-Identifier: MIT

#include "host/glfwHost.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <utility>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "primitives/minMax.h"

#ifdef MCV_ENABLE_PROFILING
#include "utils/fpsCounter.h"
#endif

namespace
{

constexpr monsterCatVisualizer::primitives::MinMax<std::size_t> threadsCountValidator{1, 4};
constexpr double pollEventsTimeoutSeconds = 0.05;
constexpr double sleepTimeoutSeconds = 0.025;

void errorCallback(int error, const char* description)
{
    std::cerr << "GLFW error: " << error << ": " << description << std::endl;
}

} // namespace

namespace monsterCatVisualizerOpenGL::host
{

GlfwHost::~GlfwHost()
{
    deinitializeRendering();
    deinitializeAnimation();
    deinitializeGLFW();
    deinitializeBasicModels();
}

int GlfwHost::run(const VisualizerConfig& config,
    const CreateWindowFunc& createWindow,
    const ConfigureWindowFunc& configureWindow,
    const UpdateWindowFunc& updateWindow)
{
    initializeBasicModels(config.animationSpeedMultiplier);
    initializeGLFW(createWindow, configureWindow);

    auto renderObjectCreationLayersStorage = initializeAnimation(config);
    initializeRendering(std::move(renderObjectCreationLayersStorage));

    const auto window = m_renderTarget->getWindow();
    while (!glfwWindowShouldClose(window) &&
        !m_stop.load(std::memory_order_relaxed))
    {
        if (updateWindow)
        {
            updateWindow(window);

            if (glfwWindowShouldClose(window))
                break;
        }

        // Avoid spinning the main thread while renderLoop() draws continuously.
        glfwWaitEventsTimeout(pollEventsTimeoutSeconds);
    }

    deinitializeRendering();
    deinitializeAnimation();

    if (m_renderError)
        std::rethrow_exception(m_renderError);

    return 0;
}

void GlfwHost::initializeBasicModels(double animationSpeedMultiplier)
{
    m_taskScheduler = std::make_shared<TaskScheduler>(
        std::clamp<std::size_t>(
            std::thread::hardware_concurrency(),
            threadsCountValidator.min,
            threadsCountValidator.max));
    m_animationClock = std::make_shared<AnimationClock>();
    m_animationClock->setSpeedMultiplier(animationSpeedMultiplier);
    m_viewportState = std::make_shared<ViewportState>();
}

void GlfwHost::deinitializeBasicModels()
{
    m_taskScheduler.reset();
    m_animationClock.reset();
    m_viewportState.reset();
}

void GlfwHost::initializeGLFW(const CreateWindowFunc& createWindow,
    const ConfigureWindowFunc& configureWindow)
{
    glfwSetErrorCallback(errorCallback);

    if (glfwInit() != GLFW_TRUE)
        throw std::runtime_error("GlfwHost: glfwInit failed");

    m_glfwInitialized = true;

    glfwDefaultWindowHints();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_DEPTH_BITS, 0);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    m_renderTarget = std::make_unique<RenderTarget>(m_viewportState);
    m_renderTarget->initializeWindow(createWindow, configureWindow);
}

void GlfwHost::deinitializeGLFW()
{
    m_renderTarget.reset();

    if (m_glfwInitialized)
        glfwTerminate();
}

GlfwHost::RenderObjectCreationLayersStorage GlfwHost::initializeAnimation(
    const VisualizerConfig& config)
{
    m_scene = std::make_unique<Scene>(m_animationClock, m_viewportState);
    return m_scene->initializeAnimation(config, m_taskScheduler);
}

void GlfwHost::deinitializeAnimation()
{
    m_scene.reset();
}

void GlfwHost::initializeRendering(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage)
{
    // The new context is not current on the main thread.
    // Only renderLoop() makes it current and calls OpenGL.
    m_renderThread = std::thread(
        &GlfwHost::renderLoop,
        this,
        std::move(renderObjectCreationLayersStorage));
}

void GlfwHost::deinitializeRendering()
{
    m_stop.store(true, std::memory_order_relaxed);

    if (m_renderThread.joinable())
        m_renderThread.join();
}

void GlfwHost::renderLoop(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage) noexcept
{
    try
    {
        m_renderTarget->initializeRendering(std::move(renderObjectCreationLayersStorage));

#ifdef MCV_ENABLE_PROFILING
        utils::FpsCounter fpsCounter;
#endif

        while (!m_stop.load(std::memory_order_relaxed))
        {
            if (m_renderTarget->renderFrame(m_animationClock->getTimeSample()))
            {
#ifdef MCV_ENABLE_PROFILING
                fpsCounter.frameRendered();
#endif
            }
            else
            {
#ifdef MCV_ENABLE_PROFILING
                fpsCounter.reset();
#endif
                std::this_thread::sleep_for(std::chrono::duration<double>(sleepTimeoutSeconds));
            }
        }
    }
    catch (...)
    {
        m_renderError = std::current_exception();
        m_stop.store(true, std::memory_order_relaxed);
        // Wake the main thread if it is waiting for events.
        glfwPostEmptyEvent();
    }

    m_renderTarget->deinitializeRendering();
}

} // namespace monsterCatVisualizerOpenGL::host
