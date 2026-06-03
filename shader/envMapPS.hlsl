
#include "common.hlsl"


Texture2D g_Texture : register(t0);
Texture2D g_EnvTexture : register(t1);

SamplerState g_SamplerState : register(s0);

static float PI = 3.141592653589;

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{

    float3 eyev = In.WorldPosition.xyz - CameraPosition.xyz;
    eyev = normalize(eyev);
    
    float3 normal = normalize(In.Normal.xyz);
    
    float3 refv = reflect(eyev.xyz, normal);
    refv = normalize(refv);
    
   
    float3 reflactv = refract(eyev.xyz, normal,0.5);
    reflactv = normalize(reflactv);
    
    
    if (Material.TextureEnable)
    {
        outDiffuse = g_EnvTexture.Sample(g_SamplerState, In.TexCoord);
        outDiffuse *= In.Diffuse;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }

    
    float2 envTextureCoord;
    envTextureCoord.x = atan2(refv.x, refv.z) / (PI * 2) + 0.5f;
    envTextureCoord.y = acos(refv.y) / PI;
    
  //  float3 EnvMap = g_EnvTexture.Sample(g_SamplerState, envTextureCoord);
 
    float3 EnvMap = g_EnvTexture.SampleLevel(g_SamplerState, envTextureCoord,5);
    //同じ効果
    //float3 EnvMap = g_EnvTexture.SampleBias(g_SamplerState, envTextureCoord,4);
    
 
    float2 refTextureCoord;
    refTextureCoord.x = atan2(reflactv.x, reflactv.z) / (PI * 2) + 0.5f;
    refTextureCoord.y = acos(reflactv.y) / PI;
    
    float3 refMap = g_EnvTexture.Sample(g_SamplerState, refTextureCoord);
 
    
    //フレネル反射
    float f0 = 0.2f;
    float d = dot(-eyev, normal);
    float fresnel = f0 + (1.0 - f0) * pow((1.0 - d), 3.0f);
    //屈折ボール
    outDiffuse.rgb = lerp(refMap, EnvMap, fresnel);
    //ミラーボール
    //outDiffuse.rgb = EnvMap;
    
    outDiffuse.a = 1.0f;
    
    
    
    //float fogColor = float3(1.0, 1.0, 1.0);
    
    //float fog = In.Depth * 0.1;
    //outDiffuse.rgb = outDiffuse.rgb * (1.0 - fog)
    //                + fogColor * fog;
    
}
