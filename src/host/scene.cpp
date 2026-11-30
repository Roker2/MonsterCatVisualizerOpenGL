// SPDX-License-Identifier: MIT

#include "host/scene.h"

#include <stdexcept>
#include <tuple>
#include <utility>

namespace
{

template <typename Desc,
    typename AnimationOrchestrator, typename RenderObjectCreationLayersStorage,
    typename AnimatorTuple, typename RenderObjectTuple>
void create(AnimationOrchestrator& animationOrchestrator,
    RenderObjectCreationLayersStorage& renderObjectCreationLayersStorage,
    monsterCatVisualizerOpenGL::utils::RenderLayer renderLayer,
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
    auto& renderObjectCreationStorage = renderObjectCreationLayersStorage.storage.at(static_cast<std::size_t>(renderLayer));
    renderObjectCreationStorage.emplace_back(std::move(renderObjectCreationFunc));
}

} // namespace

namespace monsterCatVisualizerOpenGL::host
{

Scene::Scene(AnimationClockPtr animationClock,
    ViewportStatePtr viewportState)
    : m_animationClock(std::move(animationClock)),
    m_viewportState(std::move(viewportState))
{
    if (!m_animationClock)
        throw std::invalid_argument("Scene: empty animation clock");
    if (!m_viewportState)
        throw std::invalid_argument("Scene: empty viewport state");
}

Scene::RenderObjectCreationLayersStorage Scene::initializeAnimation(
    const VisualizerConfig& config, TaskSchedulerPtr taskScheduler)
{
    using CloudsDescriptor = utils::AnimationFactory::CloudsDescriptor;
    using LinesDescriptor = utils::AnimationFactory::LinesDescriptor;
    using ParticlesDescriptor = utils::AnimationFactory::ParticlesDescriptor;
    using MusicBarsDescriptor = utils::AnimationFactory::MusicBarsDescriptor;

    if (m_animationOrchestrator)
        throw std::logic_error("Scene: animation already initialized");

    m_animationOrchestrator = std::make_unique<AnimationOrchestrator>(
        taskScheduler, m_animationClock, m_viewportState);

    RenderObjectCreationLayersStorage renderObjectCreationLayersStorage;

    if (config.clouds.enabled)
    {
        auto themeColorState = std::make_shared<monsterCatVisualizer::utils::ThemeColorState>();
        themeColorState->setColor(config.clouds.themeColor);
        create<CloudsDescriptor>(
            *m_animationOrchestrator, renderObjectCreationLayersStorage,
            utils::RenderLayer::Background,
            config.clouds.updateIntervalSeconds,
            std::make_tuple(themeColorState, config.clouds.generation),
            std::make_tuple(themeColorState, config.clouds.generation.elementsDensity));
    }

    if (config.lines.enabled)
    {
        create<LinesDescriptor>(
            *m_animationOrchestrator, renderObjectCreationLayersStorage,
            utils::RenderLayer::Background,
            config.lines.updateIntervalSeconds,
            std::make_tuple(config.lines.generation),
            std::make_tuple(config.lines.generation.elementsDensity));
    }

    if (config.particles.enabled)
    {
        create<ParticlesDescriptor>(
            *m_animationOrchestrator, renderObjectCreationLayersStorage,
            utils::RenderLayer::Background,
            config.particles.updateIntervalSeconds,
            std::make_tuple(config.particles.generation),
            std::make_tuple(config.particles.generation.elementsDensity));
    }

    if (config.musicBars.enabled)
    {
        auto musicBarsState = std::make_shared<monsterCatVisualizer::utils::MusicBarsState>();
        musicBarsState->set(config.musicBars.state);
        create<MusicBarsDescriptor>(
            *m_animationOrchestrator, renderObjectCreationLayersStorage,
            utils::RenderLayer::Overlay,
            config.musicBars.updateIntervalSeconds,
            std::make_tuple(musicBarsState, config.musicBars.count),
            std::make_tuple(musicBarsState));
    }

    return renderObjectCreationLayersStorage;
}

} // namespace monsterCatVisualizerOpenGL::host
