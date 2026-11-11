#version 330 core

in vec2 vTexCoord;
in vec3 vNormal;

uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform sampler2D uTexture;

const float ambientStrength = 0.25;

out vec4 FragColor;

void main()
{
    vec3 n = normalize(vNormal);
    float diffuse = max(dot(n, uLightDir), 0.0);
    vec3 ambient = uLightColor * ambientStrength;
    vec3 texColor = texture(uTexture, vTexCoord).rgb;
    FragColor = vec4(texColor* (ambient+diffuse*uLightColor), 1.0);
}
