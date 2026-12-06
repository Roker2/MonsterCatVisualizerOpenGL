// SPDX-License-Identifier: MIT

#include "host/glfwHost.h"

#include <algorithm>
#include <cstddef>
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

constexpr int openGLVersionMajor = 3;
constexpr int openGLVersionMinor = 3;
constexpr int multisamplingSamples = 4;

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
    deinitializeScenes();
    deinitializeRenderTargets();
    deinitializeGLFW();
    deinitializeBasicModels();
}

int GlfwHost::run(const VisualizerConfig& config,
    const CreateWindowFunc& createWindow,
    const ConfigureWindowFunc& configureWindow,
    const UpdateWindowFunc& updateWindow)
{
    const std::vector<WindowDescriptor> windows =
    {
        {createWindow, configureWindow, updateWindow}
    };
    return run(config, windows);
}

int GlfwHost::run(const VisualizerConfig& config,
    const std::vector<WindowDescriptor>& windowDescriptors)
{
    if (windowDescriptors.empty())
        throw std::runtime_error("GlfwHost: run requires at least one window");

    // TODO: remove
    if (config.visualizerMode != VisualizerMode::Independent)
        throw std::invalid_argument(
            "GlfwHost: unsupported visualizer mode");

    initializeBasicModels(config.animationSpeedMultiplier);
    initializeGLFW();

    std::vector<ViewportStatePtr> viewportStates;
    for (const auto& windowDescriptor : windowDescriptors)
    {
        auto viewportState = std::make_shared<ViewportState>();
        viewportStates.emplace_back(viewportState);

        GLFWwindow* sharedWindow =
            (config.visualizerMode != VisualizerMode::Independent &&
                !m_renderTargets.empty())
            ? m_renderTargets.front()->getWindow()
            : nullptr;

        initializeRenderTarget(viewportState,
            windowDescriptor.createWindow,
            windowDescriptor.configureWindow,
            sharedWindow);
    }

    RenderInitializationContext renderInitializationContext
    {
        config.visualizerMode, {}
    };

    switch (renderInitializationContext.visualizerMode)
    {
        case VisualizerMode::Independent:
        {
            for (std::size_t index = 0; index < windowDescriptors.size(); ++index)
            {
                renderInitializationContext.storage.emplace_back(
                    initializeScene(viewportStates[index], config));
            }
            break;
        }
        case VisualizerMode::Duplicate:
        {
            // TODO: impl later
            break;
        }
        case VisualizerMode::Span:
        {
            // TODO: impl later
            break;
        }
    }

    initializeRendering(std::move(renderInitializationContext));

    while (!m_stop.load(std::memory_order_relaxed))
    {
        bool shouldClose = false;
        for (std::size_t index = 0; index < windowDescriptors.size(); ++index)
        {
            const auto& windowDescriptor = windowDescriptors[index];
            auto* window = m_renderTargets[index]->getWindow();

            if (glfwWindowShouldClose(window))
            {
                shouldClose = true;
                break;
            }

            if (windowDescriptor.updateWindow)
            {
                windowDescriptor.updateWindow(window);
            }

            if (glfwWindowShouldClose(window))
            {
                shouldClose = true;
                break;
            }
        }

        if (shouldClose)
        {
            break;
        }

        // Avoid spinning the main thread while renderLoop() draws continuously.
        glfwWaitEventsTimeout(pollEventsTimeoutSeconds);
    }

    deinitializeRendering();
    deinitializeScenes();
    deinitializeRenderTargets();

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
}

void GlfwHost::deinitializeBasicModels()
{
    m_taskScheduler.reset();
    m_animationClock.reset();
}

void GlfwHost::initializeGLFW()
{
    glfwSetErrorCallback(errorCallback);

    if (glfwInit() != GLFW_TRUE)
        throw std::runtime_error("GlfwHost: glfwInit failed");

    m_glfwInitialized = true;
}

void GlfwHost::deinitializeGLFW()
{
    if (m_glfwInitialized)
        glfwTerminate();
}

void GlfwHost::initializeRenderTarget(ViewportStatePtr viewportState,
    const CreateWindowFunc& createWindow,
    const ConfigureWindowFunc& configureWindow,
    GLFWwindow* sharedWindow)
{
    glfwDefaultWindowHints();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, openGLVersionMajor);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, openGLVersionMinor);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, multisamplingSamples);
    glfwWindowHint(GLFW_DEPTH_BITS, 0);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    auto renderTarget = std::make_unique<RenderTarget>(viewportState);
    renderTarget->initializeWindow(createWindow, configureWindow, sharedWindow);

    m_renderTargets.emplace_back(std::move(renderTarget));
}

void GlfwHost::deinitializeRenderTargets()
{
    m_renderTargets.clear();
}

GlfwHost::RenderObjectCreationLayersStorage GlfwHost::initializeScene(
    ViewportStatePtr viewportState,
    const VisualizerConfig& config)
{
    auto scene = std::make_unique<Scene>(m_animationClock, viewportState);
    auto renderObjectCreationLayersStorage = scene->initializeAnimation(config, m_taskScheduler);

    m_scenes.emplace_back(std::move(scene));
    return renderObjectCreationLayersStorage;
}

void GlfwHost::deinitializeScenes()
{
    m_scenes.clear();
}

void GlfwHost::initializeRendering(RenderInitializationContext&& renderInitializationContext)
{
    m_renderThread = std::thread(
        &GlfwHost::renderLoop,
        this,
        std::move(renderInitializationContext));
}

void GlfwHost::deinitializeRendering()
{
    m_stop.store(true, std::memory_order_relaxed);

    if (m_renderThread.joinable())
        m_renderThread.join();
}

void GlfwHost::renderLoop(RenderInitializationContext&& renderInitializationContext) noexcept
{
    try
    {
        switch (renderInitializationContext.visualizerMode)
        {
            case VisualizerMode::Independent:
            {
                if (renderInitializationContext.storage.size() != m_renderTargets.size())
                    throw std::runtime_error("GlfwHost: inconsistent render initialization context");

                for (std::size_t index = 0; index < m_renderTargets.size(); ++index)
                {
                    const auto& renderTarget = m_renderTargets[index];
                    renderTarget->initializeRendering(
                        std::move(renderInitializationContext.storage[index]));
                }
                break;
            }
            case VisualizerMode::Duplicate:
            {
                // TODO: impl later
                break;
            }
            case VisualizerMode::Span:
            {
                // TODO: impl later
                break;
            }
        }

#ifdef MCV_ENABLE_PROFILING
        utils::FpsCounter fpsCounter;
#endif

        while (!m_stop.load(std::memory_order_relaxed))
        {
            const auto timeSample = m_animationClock->getTimeSample();
            bool frameRendered = false;

            // TODO: impl Duplicate and Span
            for (const auto& renderTarget : m_renderTargets)
            {
                frameRendered = renderTarget->renderFrame(timeSample) || frameRendered;
            }

            if (frameRendered)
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

    for (const auto& renderTarget : m_renderTargets)
    {
        try
        {
            renderTarget->deinitializeRendering();
        }
        catch (...)
        {
            if (!m_renderError)
                m_renderError = std::current_exception();
        }
    }
}

} // namespace monsterCatVisualizerOpenGL::host
