// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include "utils/renderLayer.h"
#include "rendering/iRenderObject.h"

namespace monsterCatVisualizerOpenGL::rendering
{

/**
 * All methods run on the render thread with an active OpenGL context.
 */
class OpenGLRenderer
{
public:
    using IRenderObjectPtr = std::unique_ptr<IRenderObject>;
    using RenderObjectContainer = std::vector<IRenderObjectPtr>;
    using Storage = std::array<RenderObjectContainer,
        static_cast<std::size_t>(utils::RenderLayer::Count)>;

    OpenGLRenderer() = default;

    OpenGLRenderer(const OpenGLRenderer&) = delete;
    OpenGLRenderer& operator=(const OpenGLRenderer&) = delete;

    void initialize();
    void resize(std::int32_t viewportWidth, std::int32_t viewportHeight);
    void clearFrame();
    void renderLayer(const RenderFrameContext& frame, utils::RenderLayer renderLayer);

    void addRenderObject(IRenderObjectPtr&& renderObject,
        utils::RenderLayer renderLayer);

    void removeAllRenderObjects();

private:
    Storage m_renderObjects;
};

} // namespace monsterCatVisualizerOpenGL::rendering
