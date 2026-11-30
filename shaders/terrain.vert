#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 uTransform;

out vec2 vTexCoord;
out vec3 vNormal;
out vec3 vWorldPos;

void main()
{
    vWorldPos = aPos;
    vTexCoord = aTexCoord;
    vNormal = aNormal;
    gl_Position = uTransform * vec4(aPos, 1.0);
}
