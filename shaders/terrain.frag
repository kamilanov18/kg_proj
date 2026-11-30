#version 330 core

in vec2 vTexCoord;
in vec3 vNormal;
in vec3 vWorldPos;

uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform sampler2D uTexture;

const float ambientStrength = 0.25;

out vec4 FragColor;

const int MAX_POINT_LIGHTS = 16;
uniform int   uPointLightCount;
uniform vec3  uPointLightPos[MAX_POINT_LIGHTS];
uniform vec3  uPointLightColor[MAX_POINT_LIGHTS];
uniform float uPointLightRadius[MAX_POINT_LIGHTS];

vec3 PointLights(vec3 worldPos, vec3 n)
{
    vec3 sum = vec3(0.0);
    for (int i = 0; i < uPointLightCount; ++i)
    {
        vec3 toLight = uPointLightPos[i] - worldPos;
        float d = length(toLight);
        float attenuation = clamp(1.0 - d / uPointLightRadius[i], 0.0, 1.0);
        attenuation *= attenuation;
        sum += uPointLightColor[i] * attenuation * max(dot(n, toLight / max(d, 1e-4)), 0.0);
    }
    return sum;
}

void main()
{
    vec3 n = normalize(vNormal);
    float diffuse = max(dot(n, uLightDir), 0.0);
    vec3 ambient = uLightColor * ambientStrength;
    vec3 texColor = texture(uTexture, vTexCoord).rgb;
    vec3 light = ambient + diffuse * uLightColor + PointLights(vWorldPos, n);
    FragColor = vec4(texColor * light, 1.0);
}
