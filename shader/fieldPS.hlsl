
#include "common.hlsl"


Texture2D g_Texture : register(t0); // テクスチャ０番
Texture2D g_TextureSoil : register(t1); // テクスチャ０番

SamplerState g_SamplerState : register(s0); // サンプラー０番

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    if (Material.TextureEnable)
    {
        outDiffuse = g_Texture.Sample(g_SamplerState, In.TexCoord)*In.Diffuse.a; // テクスチャの色を取得
   
        outDiffuse += g_TextureSoil.Sample(g_SamplerState, In.TexCoord) * (1.0-In.Diffuse.a); // テクスチャの色を取得
        outDiffuse *= In.Diffuse; // デフューズ(頂点の明るさ)を合成
    }
    else
    {
        outDiffuse = In.Diffuse;
    }
    
    //height fog
    float3 heightFogColor = float3(0.0, 0.1, 0.2);
    float heightFog = saturate(-In.WorldPosition.y * 0.5f);
    
    outDiffuse.rgb = outDiffuse.rgb * (1.0 - heightFog)
                    + heightFogColor * heightFog;
    
    outDiffuse.a = 1.0;
}


