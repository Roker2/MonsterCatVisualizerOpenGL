// SPDX-License-Identifier: MIT

#pragma once

#include <atomic>
#include <exception>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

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
    using VisualizerMode = monsterCatVisualizer::models::VisualizerMode;
    using VisualizerConfig = monsterCatVisualizer::models::VisualizerConfig;
    using TaskScheduler = Scene::TaskScheduler;
    using TaskSchedulerPtr = Scene::TaskSchedulerPtr;
    using AnimationClock = Scene::AnimationClock;
    using AnimationClockPtr = Scene::AnimationClockPtr;
    using ViewportState = Scene::ViewportState;
    using ViewportStatePtr = Scene::ViewportStatePtr;
    using RenderObjectCreationLayersStorage = Scene::RenderObjectCreationLayersStorage;

    using ScenePtr = std::unique_ptr<Scene>;
    using RenderTargetPtr = std::unique_ptr<RenderTarget>;
    using SceneStorage = std::vector<ScenePtr>;
    using RenderTargetStorage = std::vector<RenderTargetPtr>;

    using CreateWindowFunc = RenderTarget::CreateWindowFunc;
    using ConfigureWindowFunc = RenderTarget::ConfigureWindowFunc;
    using UpdateWindowFunc = std::function<void(GLFWwindow*)>;

    struct WindowDescriptor
    {
        CreateWindowFunc createWindow;
        ConfigureWindowFunc configureWindow;
        UpdateWindowFunc updateWindow;
    };

    GlfwHost() = default;
    ~GlfwHost();

    GlfwHost(const GlfwHost&) = delete;
    GlfwHost& operator=(const GlfwHost&) = delete;

    int run(const VisualizerConfig& config,
        const CreateWindowFunc& createWindow,
        const ConfigureWindowFunc& configureWindow = {},
        const UpdateWindowFunc& updateWindow = {});
    int run(const VisualizerConfig& config,
        const std::vector<WindowDescriptor>& windowDescriptors);

private:
    struct RenderInitializationContext
    {
        using Storage = std::vector<RenderObjectCreationLayersStorage>;
        VisualizerMode visualizerMode{};
        Storage storage;
    };

    void initializeBasicModels(double animationSpeedMultiplier);
    void deinitializeBasicModels();

    void initializeGLFW();
    void deinitializeGLFW();

    void initializeRenderTarget(ViewportStatePtr viewportState,
        const CreateWindowFunc& createWindow,
        const ConfigureWindowFunc& configureWindow,
        GLFWwindow* sharedWindow);
    void deinitializeRenderTargets();

    RenderObjectCreationLayersStorage initializeScene(ViewportStatePtr viewportState,
        const VisualizerConfig& config);
    void deinitializeScenes();

    void initializeRendering(RenderInitializationContext&& renderInitializationContext);
    void deinitializeRendering();
    void renderLoop(RenderInitializationContext&& renderInitializationContext) noexcept;

    bool m_glfwInitialized{};
    std::thread m_renderThread;
    std::atomic<bool> m_stop{false};
    std::exception_ptr m_renderError;

    TaskSchedulerPtr m_taskScheduler;
    AnimationClockPtr m_animationClock;

    SceneStorage m_scenes;
    RenderTargetStorage m_renderTargets;
};

} // namespace monsterCatVisualizerOpenGL::host
