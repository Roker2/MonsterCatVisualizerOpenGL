// SPDX-License-Identifier: MIT

#include "rendering/backgroundTextureRenderer.h"

#include <stdexcept>

#include "shaders.h"

namespace monsterCatVisualizerOpenGL::rendering
{

BackgroundTextureRenderer::BackgroundTextureRenderer()
    : m_shaderProgram(
        shaders::backgroundTextureVertex,
        shaders::backgroundTextureFragment)
{
}

void BackgroundTextureRenderer::render(
    GLuint texture, GLint offsetX, GLint offsetY)
{
    if (!m_initialized)
        initialize();

    m_shaderProgram.bind();
    m_vertexArray.bind();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    m_shaderProgram.setUniform(uniformBackgroundTexture, GLint{0});
    m_shaderProgram.setUniform(uniformOffsetX, offsetX);
    m_shaderProgram.setUniform(uniformOffsetY, offsetY);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void BackgroundTextureRenderer::initialize()
{
    if (m_initialized)
        throw std::logic_error("BackgroundTextureRenderer: already initialized");

    m_shaderProgram.createUniforms(
    {
        uniformBackgroundTexture,
        uniformOffsetX,
        uniformOffsetY
    });

#ifndef NDEBUG
    m_shaderProgram.bind();
    m_vertexArray.bind();
    m_shaderProgram.validate();
    utils::ShaderProgram::unbind();
    utils::VertexArray::unbind();
#endif

    m_initialized = true;
}

} // namespace monsterCatVisualizerOpenGL::rendering
