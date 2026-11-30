#version 330 core

in vec3 vDirection;

uniform samplerCube uSky;

out vec4 FragColor;

void main()
{
    FragColor = texture(uSky, vDirection);
}