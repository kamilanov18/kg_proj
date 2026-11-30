#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 uTransform;
uniform float uTime;
uniform int uSeed;    
uniform float uWaveAreaSize;
uniform vec3 uOceanOrigin;

out vec2 vTexCoord;
out vec3 vNormal;
out vec3 vWorldPos;
out float vWaveScale;

const float PI = 3.14159265;

const int   WAVE_COUNT      = 16;
const float MAX_WAVELENGTH  = 60.0;
const float MIN_WAVELENGTH  = 8.0;   
const float AMPLITUDE_RATIO = 0.006; 
const float STEEPNESS       = 0.35;  
const vec2  WIND_DIR        = vec2(1.0, 0.3);
const float WIND_SPREAD     = 1.2;   
const float GRAVITY         = 5.0;   
const float TIME_SCALE      = 0.4;   
const float WAVE_FADE = 150.0;     


uint hash(uint x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}


float rand(int wave, int channel)
{
    uint h = hash(uint(wave) * 4u + uint(channel) + hash(uint(uSeed)));
    return float(h >> 8) / 16777216.0;
}

void main()
{
    vTexCoord = aTexCoord;

    vec3 base = aPos + uOceanOrigin;
    vec3 offset = vec3(0.0);
    vec3 n      = vec3(0.0, 1.0, 0.0);

    float windAngle = atan(WIND_DIR.y, WIND_DIR.x);

    for (int i = 0; i < WAVE_COUNT; ++i)
    {
        float t          = (float(i) + rand(i, 0)) / float(WAVE_COUNT);
        float wavelength = MAX_WAVELENGTH * pow(MIN_WAVELENGTH / MAX_WAVELENGTH, t);

        float angle = windAngle + (rand(i, 1) * 2.0 - 1.0) * WIND_SPREAD;
        vec2  D     = vec2(cos(angle), sin(angle));

        float k      = 2.0 * PI / wavelength;
        float A      = wavelength * AMPLITUDE_RATIO * mix(0.5, 1.0, rand(i, 2));
        float omega  = sqrt(GRAVITY * k);      
        float phase0 = rand(i, 3) * 2.0 * PI;  
        float Q      = STEEPNESS / (k * A * float(WAVE_COUNT));

        float phase = k * dot(D, base.xz) - omega * uTime * TIME_SCALE + phase0;
        float c = cos(phase), s = sin(phase);

        offset.x += Q * A * D.x * c;
        offset.z += Q * A * D.y * c;
        offset.y += A * s;

        n.x -= D.x * k * A * c;
        n.z -= D.y * k * A * c;
        n.y -= Q * k * A * s;
    }

    float edgeDist  = min(min(aPos.x, uWaveAreaSize - aPos.x), min(aPos.z, uWaveAreaSize - aPos.z));
    float waveScale = smoothstep(0.0, WAVE_FADE, edgeDist);   
    vWaveScale = waveScale;
    offset *= waveScale;
    n = mix(vec3(0.0, 1.0, 0.0), n, waveScale);

    vNormal   = normalize(n);
    vWorldPos = base + offset;                                

    gl_Position = uTransform * vec4(vWorldPos, 1.0);
}
