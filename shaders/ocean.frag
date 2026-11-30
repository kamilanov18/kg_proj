#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in float vWaveScale;

uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform vec3 uCameraPos;

const float ambientStrength = 0.25;

const vec3 waterColor = vec3(0.0, 0.25, 0.35);
const float F0 = 0.02; 
const float shininess = 400;
const float specularStrength = 0.5;
const vec3 skyColor = vec3(0.6, 0.75, 0.85);

out vec4 FragColor;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos); 

    float diffuse = max(dot(n, uLightDir), 0.0);
    vec3 ambient = uLightColor * ambientStrength;

    
    float fresnelTerm = F0+ (1-F0)*pow(1-max(dot(n,V),0),5);

    vec3 H = normalize(uLightDir + V);
    float spec = pow(max(dot(n,H),0), shininess);
    vec3 specularTerm = specularStrength * spec * uLightColor;

    vec3 water = waterColor* (ambient+diffuse*uLightColor);

    float alpha = mix(0.92, 1.0, fresnelTerm);  
    vec3 color = mix(water, skyColor, fresnelTerm) + specularTerm;

    const float FOG_START = 1500.0;
    const float FOG_END   = 7500.0;
    float fog = smoothstep(FOG_START, FOG_END, length(uCameraPos - vWorldPos));
    color = mix(color, skyColor, fog);
    alpha = mix(alpha, 1.0, fog);
    alpha = mix(1.0, alpha, vWaveScale);

    FragColor = vec4(color, alpha);
}
