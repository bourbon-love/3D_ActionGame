
#include "common.hlsl"


Texture2D		g_Texture : register(t0);
SamplerState	g_SamplerState : register(s0);


void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{

    if (Material.TextureEnable)
    {
        outDiffuse = g_Texture.Sample(g_SamplerState, In.TexCoord);
        outDiffuse *= In.Diffuse * 1.0;
    }
    else
    {
        outDiffuse = In.Diffuse;
    }

    //outDiffuse.a = 1.0f;
    //float fogColor = float3(1.0, 1.0, 1.0);
    
    //float fog = In.Depth * 0.1;
    //outDiffuse.rgb = outDiffuse.rgb * (1.0 - fog)
    //                + fogColor * fog;
    
}
