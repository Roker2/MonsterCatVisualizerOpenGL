// SPDX-License-Identifier: MIT

#include "rendering/openGLRenderer.h"

#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <glad/gl.h>

namespace monsterCatVisualizerOpenGL::rendering
{

void OpenGLRenderer::initialize()
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void OpenGLRenderer::resize(std::int32_t viewportWidth, std::int32_t viewportHeight)
{
    glViewport(0, 0, viewportWidth, viewportHeight);
}

void OpenGLRenderer::clearFrame()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void OpenGLRenderer::renderLayer(const RenderFrameContext& frame,
    utils::RenderLayer renderLayer)
{
    const auto& renderObjects = m_renderObjects.at(static_cast<std::size_t>(renderLayer));
    for (const auto& object : renderObjects)
    {
        if (!object->isInitialized())
            object->initialize(frame.viewportWidth, frame.viewportHeight);

        object->synchronize();
        object->render(frame);
    }
}

void OpenGLRenderer::addRenderObject(IRenderObjectPtr&& renderObject,
    utils::RenderLayer renderLayer)
{
    if (!renderObject)
        throw std::invalid_argument("OpenGLRenderer: empty render object");

    auto& renderObjects = m_renderObjects.at(static_cast<std::size_t>(renderLayer));
    renderObjects.emplace_back(std::move(renderObject));
}

void OpenGLRenderer::removeAllRenderObjects()
{
    for (auto& renderObjects : m_renderObjects)
        renderObjects.clear();
}

} // namespace monsterCatVisualizerOpenGL::rendering
