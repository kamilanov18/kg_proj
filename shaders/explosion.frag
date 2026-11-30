#version 330 core

in vec2 vTexCoord;

uniform sampler2DArray uFrames;
uniform float uFrame;

out vec4 FragColor;

void main()
{
    vec4 color = texture(uFrames, vec3(vTexCoord, uFrame));
    if (color.a < 0.5)
        discard;            // GIF transparency is all-or-nothing
    FragColor = color;
}