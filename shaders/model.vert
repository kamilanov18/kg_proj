#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 uTransform;   
uniform mat4 uModel;       

out vec3 vNormal;
out vec2 vTexCoord;
out vec3 vWorldPos;

void main()
{
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vTexCoord = aTexCoord;
    vWorldPos = vec3(uModel * vec4(aPos, 1.0));
    gl_Position = uTransform * vec4(aPos, 1.0);
}