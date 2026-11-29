// SPDX-License-Identifier: MIT

#include "host/glfwHost.h"

#include <cstdint>
#include <chrono>
#include <iostream>
#include <stdexcept>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "utils/mathUtils.h"
#include "primitives/minMax.h"
#include "rendering/openGLRenderer.h"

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

template <typename Desc,
    typename AnimationOrchestrator, typename RenderObjectCreationStorage,
    typename AnimatorTuple, typename RenderObjectTuple>
void create(AnimationOrchestrator& animationOrchestrator,
    RenderObjectCreationStorage& renderObjectCreationStorage,
    double updateIntervalSeconds,
    AnimatorTuple&& animatorTuple,
    RenderObjectTuple&& renderObjectTuple)
{
    using AnimationFactory = monsterCatVisualizerOpenGL::utils::AnimationFactory;

    auto [animatorCreationFunc, renderObjectCreationFunc] =
        AnimationFactory::create<Desc>(
            std::forward<AnimatorTuple>(animatorTuple),
            std::forward<RenderObjectTuple>(renderObjectTuple));

    animationOrchestrator.addAnimator(animatorCreationFunc(), updateIntervalSeconds);
    renderObjectCreationStorage.emplace_back(std::move(renderObjectCreationFunc));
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
    auto renderObjectCreationStorage = initializeAnimation(config);
    initializeRendering(std::move(renderObjectCreationStorage));

    while (!glfwWindowShouldClose(m_window) &&
        !m_stop.load(std::memory_order_relaxed))
    {
        if (updateWindow)
        {
            updateWindow(m_window);

            if (glfwWindowShouldClose(m_window))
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

    m_window = createWindow();

    if (!m_window)
        throw std::runtime_error("GlfwHost: glfwCreateWindow failed");

    if (configureWindow)
        configureWindow(m_window);

    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, &GlfwHost::framebufferSizeCallback);

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(m_window, &width, &height);
    setFramebufferSize(width, height);
}

void GlfwHost::deinitializeGLFW()
{
    if (m_window)
        glfwDestroyWindow(m_window);

    if (m_glfwInitialized)
        glfwTerminate();
}

GlfwHost::RenderObjectCreationStorage GlfwHost::initializeAnimation(
    const VisualizerConfig& config)
{
    using CloudsDescriptor = utils::AnimationFactory::CloudsDescriptor;
    using LinesDescriptor = utils::AnimationFactory::LinesDescriptor;
    using ParticlesDescriptor = utils::AnimationFactory::ParticlesDescriptor;
    using MusicBarsDescriptor = utils::AnimationFactory::MusicBarsDescriptor;

    m_animationOrchestrator = std::make_unique<AnimationOrchestrator>(
        m_taskScheduler, m_animationClock, m_viewportState);

    RenderObjectCreationStorage renderObjectCreationStorage;

    if (config.clouds.enabled)
    {
        auto themeColorState = std::make_shared<monsterCatVisualizer::utils::ThemeColorState>();
        themeColorState->setColor(config.clouds.themeColor);
        create<CloudsDescriptor>(
            *m_animationOrchestrator, renderObjectCreationStorage,
            config.clouds.updateIntervalSeconds,
            std::make_tuple(themeColorState, config.clouds.generation),
            std::make_tuple(themeColorState, config.clouds.generation.elementsDensity));
    }

    if (config.lines.enabled)
    {
        create<LinesDescriptor>(
            *m_animationOrchestrator, renderObjectCreationStorage,
            config.lines.updateIntervalSeconds,
            std::make_tuple(config.lines.generation),
            std::make_tuple(config.lines.generation.elementsDensity));
    }

    if (config.particles.enabled)
    {
        create<ParticlesDescriptor>(
            *m_animationOrchestrator, renderObjectCreationStorage,
            config.particles.updateIntervalSeconds,
            std::make_tuple(config.particles.generation),
            std::make_tuple(config.particles.generation.elementsDensity));
    }

    if (config.musicBars.enabled)
    {
        auto musicBarsState = std::make_shared<monsterCatVisualizer::utils::MusicBarsState>();
        musicBarsState->set(config.musicBars.state);
        create<MusicBarsDescriptor>(
            *m_animationOrchestrator, renderObjectCreationStorage,
            config.musicBars.updateIntervalSeconds,
            std::make_tuple(musicBarsState, config.musicBars.count),
            std::make_tuple(musicBarsState));
    }

    return renderObjectCreationStorage;
}

void GlfwHost::deinitializeAnimation()
{
    m_animationOrchestrator.reset();
}

void GlfwHost::initializeRendering(RenderObjectCreationStorage&& renderObjectCreationStorage)
{
    // The new context is not current on the main thread.
    // Only renderLoop() makes it current and calls OpenGL.
    m_renderThread = std::thread(
        &GlfwHost::renderLoop,
        this,
        std::move(renderObjectCreationStorage));
}

void GlfwHost::deinitializeRendering()
{
    m_stop.store(true, std::memory_order_relaxed);

    if (m_renderThread.joinable())
        m_renderThread.join();
}

void GlfwHost::framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* host = static_cast<GlfwHost*>(glfwGetWindowUserPointer(window));
    if (host)
        host->setFramebufferSize(width, height);
}

void GlfwHost::setFramebufferSize(int width, int height)
{
    m_viewportState->setSize({ width, height });
}

void GlfwHost::renderLoop(RenderObjectCreationStorage&& renderObjectCreationStorage) noexcept
{
    try
    {
        glfwMakeContextCurrent(m_window);
        if (glfwGetCurrentContext() != m_window)
            throw std::runtime_error("GlfwHost: could not make OpenGL context current");

        if (gladLoadGL(glfwGetProcAddress) == 0)
            throw std::runtime_error("GlfwHost: could not initialize GLAD");

#ifdef MCV_ENABLE_PROFILING
        glfwSwapInterval(0);
#else
        glfwSwapInterval(1);
#endif

        // Renderer and its future GL resources are destroyed before the context is released.
        {
            rendering::OpenGLRenderer renderer;
            renderer.initialize();

#ifdef MCV_ENABLE_PROFILING
            utils::FpsCounter fpsCounter;
#endif

            for (const auto& renderObjectCreationFunc : renderObjectCreationStorage)
            {
                renderer.addRenderObject(renderObjectCreationFunc());
            }
            renderObjectCreationStorage.clear();

            ViewportSize previousSize{-1, -1};

            while (!m_stop.load(std::memory_order_relaxed))
            {
                ViewportSize currentSize = m_viewportState->getSize();
                const auto timeSample = m_animationClock->getTimeSample();

                if (!monsterCatVisualizer::utils::SpatialMathUtils::viewportSizeValid(
                    currentSize.width, currentSize.height))
                {
#ifdef MCV_ENABLE_PROFILING
                    fpsCounter.reset();
#endif
                    std::this_thread::sleep_for(std::chrono::duration<double>(sleepTimeoutSeconds));
                    continue;
                }

                const bool viewportChanged = currentSize.width != previousSize.width ||
                    currentSize.height != previousSize.height;
                if (viewportChanged)
                {
                    renderer.resize(currentSize.width, currentSize.height);
                    previousSize = currentSize;
                }

                const bool shouldRender = !timeSample.paused || viewportChanged;
                if (shouldRender)
                {
                    const rendering::RenderFrameContext frame{
                        timeSample.timeSeconds,
                        currentSize.width,
                        currentSize.height,
                        monsterCatVisualizer::utils::SpatialMathUtils::viewportToRatio(
                            currentSize.width, currentSize.height)
                    };
                    renderer.render(frame);
                    glfwSwapBuffers(m_window);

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
    }
    catch (...)
    {
        m_renderError = std::current_exception();
        m_stop.store(true, std::memory_order_relaxed);
        // Wake the main thread if it is waiting for events.
        glfwPostEmptyEvent();
    }

    glfwMakeContextCurrent(nullptr);
}

} // namespace monsterCatVisualizerOpenGL::host
