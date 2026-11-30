// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

#include "utils/renderLayer.h"
#include "animation/cloudsAnimator.h"
#include "animation/linesAnimator.h"
#include "animation/musicBarsAnimator.h"
#include "animation/particlesAnimator.h"
#include "rendering/cloudRenderObject.h"
#include "rendering/lineRenderObject.h"
#include "rendering/musicBarRenderObject.h"
#include "rendering/particleRenderObject.h"

namespace monsterCatVisualizerOpenGL::utils
{

/** It could be the rainbow factory */
struct AnimationFactory
{
    using IAnimator = monsterCatVisualizer::animation::IAnimator;
    using IAnimatorPtr = std::shared_ptr<IAnimator>;
    using IRenderObject = rendering::IRenderObject;
    using IRenderObjectPtr = std::unique_ptr<IRenderObject>;

    using AnimatorCreationFunc = std::function<IAnimatorPtr()>;
    using RenderObjectCreationFunc = std::function<IRenderObjectPtr()>;

    struct RenderObjectCreationLayersStorage
    {
        using FuncContainer = std::vector<RenderObjectCreationFunc>;
        using Storage = std::array<FuncContainer,
            static_cast<std::size_t>(RenderLayer::Count)>;

        Storage storage{};
    };

    template <typename Desc>
    struct AnimationFactoryDescriptor
    {
        using Animator = typename Desc::Animator;
        using RenderObject = typename Desc::RenderObject;

        using DataModel = typename RenderObject::DataModel;
        using DataModelGpu = typename RenderObject::DataModelGpu;

        using Storage = typename RenderObject::Storage;
        using StoragePtr = typename RenderObject::StoragePtr;
    };

    struct CloudsDescriptor
    {
        using Animator = monsterCatVisualizer::animation::CloudsAnimator;
        using RenderObject = monsterCatVisualizerOpenGL::rendering::CloudRenderObject;
    };

    struct LinesDescriptor
    {
        using Animator = monsterCatVisualizer::animation::LinesAnimator;
        using RenderObject = monsterCatVisualizerOpenGL::rendering::LineRenderObject;
    };

    struct ParticlesDescriptor
    {
        using Animator = monsterCatVisualizer::animation::ParticlesAnimator;
        using RenderObject = monsterCatVisualizerOpenGL::rendering::ParticleRenderObject;
    };

    struct MusicBarsDescriptor
    {
        using Animator = monsterCatVisualizer::animation::MusicBarsAnimator;
        using RenderObject = monsterCatVisualizerOpenGL::rendering::MusicBarRenderObject;
    };

    /**
     * Creation functions must be invoked exactly once.
     * @return two functors: create animator, create render object
     */
    template <typename Desc, typename AnimatorTuple, typename RenderObjectTuple>
    static auto create(AnimatorTuple&& animatorTuple, RenderObjectTuple&& renderObjectTuple)
    {
        using FactoryDescriptor = AnimationFactoryDescriptor<Desc>;
        auto storage = std::make_shared<typename FactoryDescriptor::Storage>();

        AnimatorCreationFunc animatorCreationFunc =
            [animatorTuple = std::forward<AnimatorTuple>(animatorTuple), storage]() mutable
        {
            return std::apply([&](auto&&... items)
            {
                return std::make_shared<typename Desc::Animator>(
                    std::forward<decltype(items)>(items)..., std::move(storage));
            }, std::move(animatorTuple));
        };

        RenderObjectCreationFunc renderObjectCreationFunc =
            [renderObjectTuple = std::forward<RenderObjectTuple>(renderObjectTuple), storage]() mutable
        {
            return std::apply([&](auto&&... items)
            {
                return std::make_unique<typename Desc::RenderObject>(
                    std::forward<decltype(items)>(items)..., std::move(storage));
            }, std::move(renderObjectTuple));
        };

        return std::make_tuple(
            std::move(animatorCreationFunc),
            std::move(renderObjectCreationFunc));
    }
};

} // namespace monsterCatVisualizerOpenGL::utils
