cbuffer WorldBuffer : register(b0)
{
    matrix g_World;
};

cbuffer ViewBuffer : register(b1)
{
    matrix g_View;
};

cbuffer ProjectionBuffer : register(b2)
{
    matrix g_Projection;
};

cbuffer MaterialBuffer : register(b3)
{
    float4 g_Diffuse;
    float4 g_Ambient;
    bool g_TextureEnable;
};

cbuffer BoneMatrices : register(b5)
{
    matrix g_BoneMatrices[256];
};

struct VS_INPUT
{
    float3 Position : POSITION;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 TexCoord : TEXCOORD0;
    uint4 BoneIndices : BLENDINDICES;
    float4 BoneWeights : BLENDWEIGHT;
};

struct VS_OUTPUT
{
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD1;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 TexCoord : TEXCOORD0;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    
    float4 skinnedPosition = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float3 skinnedNormal = float3(0.0f, 0.0f, 0.0f);
    
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        float weight = input.BoneWeights[i];
        
        if (weight > 0.001f)
        {
            uint boneIndex = input.BoneIndices[i];
            
            if (boneIndex < 256)
            {
                float4 localPosition = mul(float4(input.Position, 1.0f), g_BoneMatrices[boneIndex]);
                skinnedPosition += localPosition * weight;
                
                float3 localNormal = mul(input.Normal, (float3x3) g_BoneMatrices[boneIndex]);
                skinnedNormal += localNormal * weight;
            }
        }
    }
    
    float totalWeight = input.BoneWeights.x + input.BoneWeights.y +
                       input.BoneWeights.z + input.BoneWeights.w;
    
    if (totalWeight < 0.001f)
    {
        skinnedPosition = float4(input.Position, 1.0f);
        skinnedNormal = input.Normal;
    }
    
    float4 worldPosition = mul(skinnedPosition, g_World);
    output.WorldPos = worldPosition.xyz;
    
    float4 viewPosition = mul(worldPosition, g_View);
    output.Position = mul(viewPosition, g_Projection);
    
    output.Normal = normalize(mul(skinnedNormal, (float3x3) g_World));
    
    output.Color = input.Color;
    output.TexCoord = input.TexCoord;
    
    return output;
}