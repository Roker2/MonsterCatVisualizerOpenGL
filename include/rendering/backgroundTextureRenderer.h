// SPDX-License-Identifier: MIT

#pragma once

#include "utils/shaderProgram.h"
#include "utils/vertexArray.h"

namespace monsterCatVisualizerOpenGL::rendering
{

class BackgroundTextureRenderer
{
public:
    static constexpr char uniformBackgroundTexture[] = "uBackgroundTexture";
    static constexpr char uniformOffsetX[] = "uOffsetX";
    static constexpr char uniformOffsetY[] = "uOffsetY";

    BackgroundTextureRenderer();

    BackgroundTextureRenderer(
        const BackgroundTextureRenderer&) = delete;
    BackgroundTextureRenderer& operator=(
        const BackgroundTextureRenderer&) = delete;

    void render(GLuint texture, GLint offsetX, GLint offsetY);

private:
    void initialize();

    utils::ShaderProgram m_shaderProgram;
    utils::VertexArray m_vertexArray;
    bool m_initialized{};
};

} // namespace monsterCatVisualizerOpenGL::rendering
