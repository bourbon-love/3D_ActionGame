
#include "common.hlsl"


Texture2D		g_Texture : register(t0);
Texture2D		g_EnvTexture : register(t1);

SamplerState	g_SamplerState : register(s0);

static float PI = 3.141592653589;

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{

    float3 eyev = In.WorldPosition.xyz - CameraPosition.xyz;
    eyev = normalize(eyev);
    
    float3 normal = normalize(In.Normal.xyz);
    
    float3 refv = reflect(eyev.xyz, normal);
    refv = normalize(refv);
    
    float2 envTextureCoord;
    envTextureCoord.x = atan2(refv.x, refv.z) / (PI * 2);
    envTextureCoord.y = acos(refv.y) / PI;
    
    
    
    
    if (Material.TextureEnable)
    {
        //outDiffuse = g_EnvTexture.Sample(g_SamplerState, envTextureCoord);
        outDiffuse = g_EnvTexture.Sample(g_SamplerState, In.TexCoord);
        outDiffuse *= In.Diffuse;
        outDiffuse.a *= In.Diffuse.a * 0.5;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }

    //ƒtƒŒƒlƒ‹”½ŽË
    float f0 = 0.1f;
    float d = dot(-eyev, normal);
    float fresnel = f0 + (1.0 - f0) * pow((1.0 - d),5.0f);
    outDiffuse.a = fresnel;
    
    //float fogColor = float3(1.0, 1.0, 1.0);
    
    //float fog = In.Depth * 0.1;
    //outDiffuse.rgb = outDiffuse.rgb * (1.0 - fog)
    //                + fogColor * fog;
    
}
