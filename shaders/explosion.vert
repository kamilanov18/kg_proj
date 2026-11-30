#version 330 core

layout(location = 0) in vec2 aCorner;   // -0.5 .. 0.5

uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uCenter;
uniform float uSize;

out vec2 vTexCoord;

void main()
{
    vec3 right = vec3(uView[0][0], uView[1][0], uView[2][0]);
    vec3 up    = vec3(uView[0][1], uView[1][1], uView[2][1]);
    vec3 world = uCenter + (right * aCorner.x + up * aCorner.y) * uSize;

    vTexCoord = vec2(aCorner.x + 0.5, 0.5 - aCorner.y);
    gl_Position = uProjection * uView * vec4(world, 1.0);
}