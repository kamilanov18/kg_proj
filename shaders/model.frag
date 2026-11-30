#version 330 core

in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vWorldPos;

uniform int  uUseColorOverride;
uniform vec3 uColorOverride;
uniform float uEmissive;

uniform vec3 uLightDir;      //toward
uniform vec3 uLightColor;
uniform vec3 uDiffuseColor;  
uniform int  uHasTexture;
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
    if (!gl_FrontFacing)
        n = -n;

    vec3 baseColor = (uHasTexture == 1) ? texture(uTexture, vTexCoord).rgb : uDiffuseColor;

    float diffuse = max(dot(n, normalize(uLightDir)), 0.0);
    vec3 light = uLightColor * (ambientStrength + diffuse);
    vec3 lit = baseColor * light;


    FragColor = vec4(mix(lit, baseColor, clamp(uEmissive, 0.0, 1.0)), 1.0);

}