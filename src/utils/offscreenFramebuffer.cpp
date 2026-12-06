// SPDX-License-Identifier: MIT

#include "utils/offscreenFramebuffer.h"

#include <stdexcept>

namespace monsterCatVisualizerOpenGL::utils
{

OffscreenFramebuffer::OffscreenFramebuffer(GLsizei samples)
    : m_samples(samples)
{
    if (samples < 0 || samples == 1)
        throw std::invalid_argument(
            "OffscreenFramebuffer: invalid sample count");
}

OffscreenFramebuffer::~OffscreenFramebuffer()
{
    release();
}

void OffscreenFramebuffer::bind() const
{
    const GLuint framebuffer = isMultisamplingEnabled()
        ? m_multisampledResources.framebuffer
        : m_textureResources.framebuffer;

    if (!framebuffer)
        throw std::logic_error(
            "OffscreenFramebuffer: not initialized");

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
}

void OffscreenFramebuffer::unbind()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void OffscreenFramebuffer::resize(GLsizei width, GLsizei height)
{
    if (width == m_width && height == m_height &&
        m_textureResources.framebuffer)
    {
        return;
    }

    validateSize(width, height);

    release();

    try
    {
        initializeTextureResources(width, height);

        if (isMultisamplingEnabled())
            initializeMultisampledResources(width, height);

        m_width = width;
        m_height = height;

        unbind();
    }
    catch (...)
    {
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);

        unbind();

        release();
        throw;
    }
}

void OffscreenFramebuffer::resolve() const
{
    if (!isMultisamplingEnabled())
        return;

    if (!m_multisampledResources.framebuffer)
        throw std::logic_error(
            "OffscreenFramebuffer: not initialized");

    glBindFramebuffer(
        GL_READ_FRAMEBUFFER,
        m_multisampledResources.framebuffer);

    glBindFramebuffer(
        GL_DRAW_FRAMEBUFFER,
        m_textureResources.framebuffer);

    glBlitFramebuffer(
        0, 0, m_width, m_height,
        0, 0, m_width, m_height,
        GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void OffscreenFramebuffer::initializeTextureResources(GLsizei width, GLsizei height)
{
    auto& resources = m_textureResources;

    if (resources.framebuffer || resources.texture)
        throw std::logic_error(
            "OffscreenFramebuffer: texture resources already initialized");

    glGenFramebuffers(1, &resources.framebuffer);
    glGenTextures(1, &resources.texture);

    if (!resources.framebuffer || !resources.texture)
        throw std::runtime_error(
            "OffscreenFramebuffer: failed to create texture resources");

    glBindTexture(GL_TEXTURE_2D, resources.texture);

    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA8,
        width, height, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindFramebuffer(GL_FRAMEBUFFER, resources.framebuffer);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D, resources.texture, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error(
            "OffscreenFramebuffer: incomplete texture framebuffer");

    glBindTexture(GL_TEXTURE_2D, 0);
}

void OffscreenFramebuffer::initializeMultisampledResources(GLsizei width, GLsizei height)
{
    auto& resources = m_multisampledResources;

    if (resources.framebuffer || resources.renderbuffer)
        throw std::logic_error(
            "OffscreenFramebuffer: multisampled resources already initialized");
    if (!isMultisamplingEnabled())
        throw std::logic_error(
            "OffscreenFramebuffer: multisampling is disabled");

    glGenFramebuffers(1, &resources.framebuffer);
    glGenRenderbuffers(1, &resources.renderbuffer);

    if (!resources.framebuffer || !resources.renderbuffer)
        throw std::runtime_error(
            "OffscreenFramebuffer: failed to create multisampled resources");

    glBindRenderbuffer(GL_RENDERBUFFER, resources.renderbuffer);

    glRenderbufferStorageMultisample(
        GL_RENDERBUFFER, m_samples,
        GL_RGBA8, width, height);

    glBindFramebuffer(GL_FRAMEBUFFER, resources.framebuffer);

    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
        GL_RENDERBUFFER, resources.renderbuffer);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error(
            "OffscreenFramebuffer: incomplete multisampled framebuffer");

    glBindRenderbuffer(GL_RENDERBUFFER, 0);
}

void OffscreenFramebuffer::validateSize(GLsizei width, GLsizei height) const
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument(
            "OffscreenFramebuffer: invalid size");

    GLint maxTextureSize{};
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);

    if (width > maxTextureSize || height > maxTextureSize)
        throw std::runtime_error(
            "OffscreenFramebuffer: texture size exceeds limit");

    if (isMultisamplingEnabled())
    {
        GLint maxRenderbufferSize{};
        GLint maxSamples{};

        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderbufferSize);
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);

        if (width > maxRenderbufferSize || height > maxRenderbufferSize)
            throw std::runtime_error(
                "OffscreenFramebuffer: renderbuffer size exceeds limit");

        if (m_samples > maxSamples)
            throw std::runtime_error(
                "OffscreenFramebuffer: sample count exceeds limit");
    }
}

void OffscreenFramebuffer::release() noexcept
{
    if (m_multisampledResources.framebuffer)
        glDeleteFramebuffers(1, &m_multisampledResources.framebuffer);

    if (m_multisampledResources.renderbuffer)
        glDeleteRenderbuffers(1, &m_multisampledResources.renderbuffer);

    if (m_textureResources.framebuffer)
        glDeleteFramebuffers(1, &m_textureResources.framebuffer);

    if (m_textureResources.texture)
        glDeleteTextures(1, &m_textureResources.texture);

    m_multisampledResources = {};
    m_textureResources = {};

    m_width = 0;
    m_height = 0;
}

} // namespace monsterCatVisualizerOpenGL::utils
