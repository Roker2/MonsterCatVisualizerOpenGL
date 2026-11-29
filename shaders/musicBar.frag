#version 330 core

flat in float fragFadeFactor;

out vec4 FragColor;

uniform vec4 uColor;

void main()
{
    FragColor = vec4(
        uColor.rgb,
        uColor.a * fragFadeFactor);
}
