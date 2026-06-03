#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

float2 ApplyRippleDistortion(float2 uv, out float3 rippleBrightness)
{
    float2 distortedUV = uv;
    rippleBrightness = float3(0, 0, 0);
    
    int activeCount = (int) RippleControl.x;
    
    for (int i = 0; i < activeCount && i < 12; i++)
    {
        float2 center = RippleData[i].xy;
        float time = RippleData[i].z;
        float maxTime = RippleData[i].w;
        int type = (int) RippleParams[i].x;
        float baseStrength = RippleParams[i].y;
        float radius = RippleParams[i].z;
        float frequency = RippleParams[i].w;
        
        float dist = distance(uv, center);
        float normalizedTime = saturate(time / maxTime);
        float decay = exp(-dist / radius) * (1.0 - normalizedTime);
        
        float wave = sin(dist * frequency - time * 8.0);
        wave *= decay * baseStrength;
        
        float fadeIn = saturate(time * 5.0);
        float distanceDecay = exp(-dist / radius);
        float timeDecay = (1.0 - normalizedTime);
        wave *= distanceDecay * timeDecay * baseStrength * fadeIn;
        
        float2 direction = normalize(uv - center + 0.0001);
        distortedUV += direction * wave;
        
        float mainRing = abs(sin(dist * frequency - time * 8.0));
        mainRing = pow(mainRing, 3.0);
        
        float subRing = abs(sin(dist * frequency * 2.0 - time * 12.0));
        subRing = pow(subRing, 5.0) * 0.3;
        
        float ring = (mainRing + subRing) * decay;
       
        rippleBrightness += ring * 0.1;
    }
    
    return distortedUV;
}

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float3 rippleGlow;
    
    float2 uv = ApplyRippleDistortion(In.TexCoord, rippleGlow);
    
    if (Material.TextureEnable)
    {
        outDiffuse = g_Texture.Sample(g_SamplerState, uv);
        outDiffuse *= In.Diffuse;
               
        outDiffuse.rgb *= 0.8;
        outDiffuse.rgb += rippleGlow;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }
}
