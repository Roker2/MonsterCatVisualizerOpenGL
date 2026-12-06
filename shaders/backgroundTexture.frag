#version 330 core

uniform sampler2D uBackgroundTexture;
uniform int uOffsetX;
uniform int uOffsetY;

out vec4 fragColor;

void main()
{
    ivec2 position = ivec2(gl_FragCoord.xy) +
        ivec2(uOffsetX, uOffsetY);

    fragColor = vec4(
        texelFetch(uBackgroundTexture, position, 0).rgb,
        1.0);
}
