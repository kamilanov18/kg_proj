#version 330 core

layout(location = 0) in vec2 aCorner;   

out vec2 vNdc;

void main()
{
    vNdc = aCorner;
    gl_Position = vec4(aCorner, 0.0, 1.0);
}