// SPDX-License-Identifier: MIT

#pragma once

#include <glad/gl.h>

namespace monsterCatVisualizerOpenGL::utils
{

/**
 * Owns an offscreen color framebuffer with optional multisampling.
 * All OpenGL operations require the owning context to be current.
 */
class OffscreenFramebuffer
{
public:
    explicit OffscreenFramebuffer(GLsizei samples);
    ~OffscreenFramebuffer();

    OffscreenFramebuffer(const OffscreenFramebuffer&) = delete;
    OffscreenFramebuffer& operator=(const OffscreenFramebuffer&) = delete;

    bool isMultisamplingEnabled() const noexcept { return m_samples > 0; }
    GLuint getTexture() const noexcept { return m_textureResources.texture; }

    void bind() const;
    static void unbind();

    void resize(GLsizei width, GLsizei height);

    void resolve() const;

private:
    struct TextureResources
    {
        GLuint framebuffer{};
        GLuint texture{};
    };

    struct MultisampledResources
    {
        GLuint framebuffer{};
        GLuint renderbuffer{};
    };

    void initializeTextureResources(GLsizei width, GLsizei height);
    void initializeMultisampledResources(GLsizei width, GLsizei height);

    void validateSize(GLsizei width, GLsizei height) const;
    void release() noexcept;

    const GLsizei m_samples;

    TextureResources m_textureResources;
    MultisampledResources m_multisampledResources;

    GLsizei m_width{};
    GLsizei m_height{};
};

} // namespace monsterCatVisualizerOpenGL::utils
