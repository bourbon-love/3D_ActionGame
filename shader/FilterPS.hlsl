#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float offset = 1.0 / 500.0;

    //float filter[3][3] =
    //{
    //    { 1.0, 2.0, 1.0 },
    //    { 2.0, 4.0, 2.0 },
    //    { 1.0, 2.0, 1.0 },
    //};

    //// First Gaussian pass (standard normalized16)
    //for (int y = -1; y <= 1; y++)
    //{
    //    for (int x = -1; x <= 1; x++)
    //    {
    //        outDiffuse += g_Texture.Sample(g_SamplerState, In.TexCoord + float2(x, y) * offset) * filter[y + 1][x + 1];
    //    }
    //}
    //outDiffuse /= 16.0f;

    // Second Gaussian pass (using exp weighting)
    float weight = 0.0f;
    float4 accum = float4(0, 0, 0, 0);

    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            float lenSq = x * x + y * y;
            float gauss = exp(-lenSq);
            accum += g_Texture.Sample(g_SamplerState, In.TexCoord + float2(x, y) * offset) * gauss;
            weight += gauss;
        }
    }

    outDiffuse = accum / weight;
    outDiffuse.a = 1.0;
}