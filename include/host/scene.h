// SPDX-License-Identifier: MIT

#pragma once

#include <memory>

#include "utils/animationClock.h"
#include "utils/viewportState.h"
#include "utils/animationFactory.h"
#include "models/visualizerConfig.h"
#include "animation/animationOrchestrator.h"

namespace monsterCatVisualizerOpenGL::host
{

/** Owns the CPU-side animation state. */
class Scene
{
public:
    using VisualizerConfig = monsterCatVisualizer::models::VisualizerConfig;
    using TaskScheduler = monsterCatVisualizer::utils::TaskScheduler;
    using TaskSchedulerPtr = std::shared_ptr<TaskScheduler>;
    using AnimationClock = monsterCatVisualizer::utils::AnimationClock;
    using AnimationClockPtr = std::shared_ptr<AnimationClock>;
    using ViewportState = monsterCatVisualizer::utils::ViewportState;
    using ViewportStatePtr = std::shared_ptr<ViewportState>;
    using AnimationOrchestrator = monsterCatVisualizer::animation::AnimationOrchestrator;
    using RenderObjectCreationLayersStorage = utils::AnimationFactory::RenderObjectCreationLayersStorage;

    explicit Scene(AnimationClockPtr animationClock,
        ViewportStatePtr viewportState);

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    /** Initialize once, after the initial viewport size is known. */
    RenderObjectCreationLayersStorage initializeAnimation(const VisualizerConfig& config,
        TaskSchedulerPtr taskScheduler);

private:
    AnimationClockPtr m_animationClock;
    ViewportStatePtr m_viewportState;
    std::unique_ptr<AnimationOrchestrator> m_animationOrchestrator;
};

} // namespace monsterCatVisualizerOpenGL::host
