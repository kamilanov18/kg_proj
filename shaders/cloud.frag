#version 330 core

in vec2 vNdc;

uniform mat4 uInvViewProjection;
uniform vec3 uCameraPos;
uniform vec3 uLightDir;        
uniform float uTime;
uniform sampler2D uSceneDepth;

out vec4 FragColor;

uniform float uCloudBottom;            
uniform float uCloudTop;

const float SCALE        = 0.006;
const int   OCTAVES      = 4;
const float COVERAGE     = 0.55;       
const float DENSITY      = 0.2;        
const float SHADOW       = 1.5;        
const vec2  WIND         = vec2(6.0, 2.0);

const vec3  SUN_COLOR    = vec3(1.0, 0.96, 0.9);
const float SUN_POWER    = 1.0;        
const vec3  AMBIENT_TOP  = vec3(0.40, 0.46, 0.55);   
const vec3  AMBIENT_BASE = vec3(0.18, 0.21, 0.26);   
const float EXPOSURE     = 1.3;


const int   MAX_STEPS   = 64;
const int   LIGHT_STEPS = 4;
const float LIGHT_STEP  = 18.0;
const float FADE_START  = 1500.0;     
const float FADE_END    = 4500.0;


vec3 Gradient(vec3 p)
{
    p = vec3(dot(p, vec3(127.1, 311.7, 74.7)),
             dot(p, vec3(269.5, 183.3, 246.1)),
             dot(p, vec3(113.5, 271.9, 124.6)));
    return -1.0 + 2.0 * fract(sin(p) * 43758.5453123);
}


float Perlin(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);
    vec3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);

    float n000 = dot(Gradient(i + vec3(0, 0, 0)), f - vec3(0, 0, 0));
    float n100 = dot(Gradient(i + vec3(1, 0, 0)), f - vec3(1, 0, 0));
    float n010 = dot(Gradient(i + vec3(0, 1, 0)), f - vec3(0, 1, 0));
    float n110 = dot(Gradient(i + vec3(1, 1, 0)), f - vec3(1, 1, 0));
    float n001 = dot(Gradient(i + vec3(0, 0, 1)), f - vec3(0, 0, 1));
    float n101 = dot(Gradient(i + vec3(1, 0, 1)), f - vec3(1, 0, 1));
    float n011 = dot(Gradient(i + vec3(0, 1, 1)), f - vec3(0, 1, 1));
    float n111 = dot(Gradient(i + vec3(1, 1, 1)), f - vec3(1, 1, 1));

    return mix(mix(mix(n000, n100, u.x), mix(n010, n110, u.x), u.y),
               mix(mix(n001, n101, u.x), mix(n011, n111, u.x), u.y), u.z);
}

float Fbm(vec3 p, int octaves)
{
    float sum = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < octaves; ++i)
    {
        sum += amplitude * Perlin(p);
        p = p * 2.03 + vec3(17.1, 31.7, 9.3);
        amplitude *= 0.5;
    }
    return sum;
}

float CloudDensity(vec3 p, int octaves)
{
    float h = (p.y - uCloudBottom) / (uCloudTop - uCloudBottom);
    if (h < 0.0 || h > 1.0)
        return 0.0;
    float profile = smoothstep(0.0, 0.15, h) * (1.0 - smoothstep(0.5, 1.0, h));

    vec3 q = (p + vec3(WIND.x, 0.0, WIND.y) * uTime) * SCALE;
    float n = Fbm(q, octaves) * 0.5 + 0.5;
    return max(n * profile - COVERAGE, 0.0) / (1.0 - COVERAGE) * DENSITY;
}

float SunTransmittance(vec3 p)
{
    float sum = 0.0;
    for (int i = 0; i < LIGHT_STEPS; ++i)
    {
        p += uLightDir * LIGHT_STEP;
        sum += CloudDensity(p, 2);
    }
    return exp(-sum * LIGHT_STEP * SHADOW);
}

float Phase(float cosAngle)
{
    const float g = 0.2;
    float denom = 1.0 + g * g - 2.0 * g * cosAngle;
    return (1.0 - g * g) / (4.0 * 3.14159265 * pow(denom, 1.5)) * 4.0 * 3.14159265;  // normalised to 1 on average
}

vec3 Unproject(vec2 ndc, float ndcDepth)
{
    vec4 world = uInvViewProjection * vec4(ndc, ndcDepth, 1.0);
    return world.xyz / world.w;
}

void main()
{
    vec3 dir = normalize(Unproject(vNdc, 1.0) - uCameraPos);
    float depth = texture(uSceneDepth, vNdc * 0.5 + 0.5).r;
    float sceneDistance = depth >= 1.0 ? 1e9 : length(Unproject(vNdc, depth * 2.0 - 1.0) - uCameraPos);

    float tEnter, tExit;
    if (abs(dir.y) < 1e-5)
    {
        if (uCameraPos.y < uCloudBottom || uCameraPos.y > uCloudTop)
            discard;
        tEnter = 0.0;
        tExit = FADE_END;
    }
    else
    {
        float t0 = (uCloudBottom - uCameraPos.y) / dir.y;
        float t1 = (uCloudTop    - uCameraPos.y) / dir.y;
        tEnter = max(min(t0, t1), 0.0);
        tExit = max(t0, t1);
    }
    tExit = min(tExit, min(sceneDistance, FADE_END));   
    if (tExit <= tEnter)
        discard;

    float stepSize = max((tExit - tEnter) / float(MAX_STEPS), 4.0);
    float jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float phase = Phase(dot(dir, uLightDir));

    vec3 light = vec3(0.0);
    float transmittance = 1.0;                          
    for (int i = 0; i < MAX_STEPS; ++i)
    {
        float t = tEnter + (float(i) + jitter) * stepSize;
        if (t >= tExit)
            break;
        vec3 p = uCameraPos + dir * t;

        float density = CloudDensity(p, OCTAVES) * (1.0 - smoothstep(FADE_START, FADE_END, t));
        if (density <= 0.0)
            continue;

        float heightFraction = (p.y - uCloudBottom) / (uCloudTop - uCloudBottom);
        vec3 ambient = mix(AMBIENT_BASE, AMBIENT_TOP, heightFraction);
        vec3 incoming = SUN_COLOR * SUN_POWER * SunTransmittance(p) * phase + ambient;

        float stepTransmittance = exp(-density * stepSize);
        light += transmittance * incoming * (1.0 - stepTransmittance);
        transmittance *= stepTransmittance;
        if (transmittance < 0.01)
            break;                                      
    }

    float alpha = 1.0 - transmittance;
    vec3 color = light / max(alpha, 1e-4);              
    color = vec3(1.0) - exp(-color * EXPOSURE);
    FragColor = vec4(color * alpha, alpha);
    
}