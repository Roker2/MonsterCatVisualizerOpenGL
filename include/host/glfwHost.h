// SPDX-License-Identifier: MIT

#pragma once

#include <atomic>
#include <exception>
#include <functional>
#include <memory>
#include <thread>

#include "host/scene.h"
#include "host/renderTarget.h"

namespace monsterCatVisualizerOpenGL::host
{

/**
 * Owns the GLFW lifecycle, animation scheduler and dedicated render thread.
 * Construct, run and destroy on the main thread.
 */
class GlfwHost
{
public:
    using VisualizerConfig = monsterCatVisualizer::models::VisualizerConfig;
    using TaskScheduler = Scene::TaskScheduler;
    using TaskSchedulerPtr = Scene::TaskSchedulerPtr;
    using AnimationClock = Scene::AnimationClock;
    using AnimationClockPtr = Scene::AnimationClockPtr;
    using ViewportState = Scene::ViewportState;
    using ViewportStatePtr = Scene::ViewportStatePtr;
    using RenderObjectCreationLayersStorage = Scene::RenderObjectCreationLayersStorage;

    using CreateWindowFunc = RenderTarget::CreateWindowFunc;
    using ConfigureWindowFunc = RenderTarget::ConfigureWindowFunc;
    using UpdateWindowFunc = std::function<void(GLFWwindow*)>;

    GlfwHost() = default;
    ~GlfwHost();

    GlfwHost(const GlfwHost&) = delete;
    GlfwHost& operator=(const GlfwHost&) = delete;

    int run(const VisualizerConfig& config,
        const CreateWindowFunc& createWindow,
        const ConfigureWindowFunc& configureWindow = {},
        const UpdateWindowFunc& updateWindow = {});

private:
    void initializeBasicModels(double animationSpeedMultiplier);
    void deinitializeBasicModels();

    void initializeGLFW(const CreateWindowFunc& createWindow,
        const ConfigureWindowFunc& configureWindow);
    void deinitializeGLFW();

    RenderObjectCreationLayersStorage initializeAnimation(const VisualizerConfig& config);
    void deinitializeAnimation();

    void initializeRendering(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage);
    void deinitializeRendering();
    void renderLoop(RenderObjectCreationLayersStorage&& renderObjectCreationLayersStorage) noexcept;

    bool m_glfwInitialized{};
    std::thread m_renderThread;
    std::atomic<bool> m_stop{false};
    std::exception_ptr m_renderError;

    TaskSchedulerPtr m_taskScheduler;
    AnimationClockPtr m_animationClock;
    ViewportStatePtr m_viewportState;

    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<RenderTarget> m_renderTarget;
};

} // namespace monsterCatVisualizerOpenGL::host
