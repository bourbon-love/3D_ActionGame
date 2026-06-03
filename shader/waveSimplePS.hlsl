#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

static float PI = 3.141592653589;

float hash(float2 p)
{
    return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);
}

float noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    
    float a = hash(i);
    float b = hash(i + float2(1.0, 0.0));
    float c = hash(i + float2(0.0, 1.0));
    float d = hash(i + float2(1.0, 1.0));
    
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

float3 GenerateWaterNormal(float2 uv, float time)
{
    float3 normal = float3(0, 1, 0);
    
    float2 uv1 = uv * 0.5 + float2(time * 0.03, 0);
    float n1 = noise(uv1);
    normal.x += (n1 - 0.5) * 0.4;
    
    float2 uv2 = uv * 1.2 + float2(-time * 0.05, time * 0.02);
    float n2 = noise(uv2);
    normal.z += (n2 - 0.5) * 0.4;
    
    float2 uv3 = uv * 2.5 + float2(time * 0.08, -time * 0.06);
    float n3 = noise(uv3);
    normal.x += (n3 - 0.5) * 0.2;
    normal.z += (n3 - 0.5) * 0.2;
    
    return normalize(normal);
}

float3 GetSkyColor(float3 direction)
{
    float t = max(0.0, direction.y) * 0.5 + 0.5;
    float3 skyTop = float3(0.3, 0.6, 0.9);
    float3 skyHorizon = float3(0.7, 0.8, 0.9);
    return lerp(skyHorizon, skyTop, t);
}

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float3 eyev = normalize(In.WorldPosition.xyz - CameraPosition.xyz);
    
    float3 baseNormal = normalize(In.Normal.xyz);
    
    float time = In.Depth * 10.0;
    float3 waveNormal = GenerateWaterNormal(In.TexCoord * 3.0, time);
    
    float3 normal = normalize(lerp(baseNormal, waveNormal, 0.5));
    
    float3 refv = reflect(eyev, normal);
    
    float3 skyColor = GetSkyColor(refv);
    
    float3 waterDeepColor = float3(0.05, 0.2, 0.3);
    float3 waterShallowColor = float3(0.2, 0.5, 0.6);
    
    float depthFactor = saturate(dot(-eyev, float3(0, 1, 0)));
    float3 waterColor = lerp(waterDeepColor, waterShallowColor, depthFactor);
    
    float f0 = 0.02;
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - saturate(dot(-eyev, normal)), 5.0);
    
    float3 finalColor = lerp(waterColor, skyColor, fresnel * 0.8);
    
    if (Light.Enable)
    {
        float3 lightDir = normalize(-Light.Direction.xyz);
        float3 halfVector = normalize(lightDir - eyev);
        float specular = pow(max(0.0, dot(normal, halfVector)), 128.0);
        finalColor += float3(1.0, 1.0, 0.9) * specular * 0.6;
    }
    
    float foam = pow(1.0 - saturate(dot(-eyev, normal)), 4.0);
    finalColor = lerp(finalColor, float3(1, 1, 1), foam * 0.1);
    
    outDiffuse.rgb = finalColor * In.Diffuse.rgb;
    outDiffuse.a = lerp(0.9, 1.0, fresnel); 
}