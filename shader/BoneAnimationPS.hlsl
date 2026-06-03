cbuffer MaterialBuffer : register(b3)
{
    float4 g_Diffuse;
    float4 g_Ambient;
    bool g_TextureEnable;
};

cbuffer LightBuffer : register(b4)
{
    bool g_LightEnable;
    float4 g_LightDirection;
    float4 g_LightAmbient;
    float4 g_LightDiffuse;
};

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

struct PS_INPUT
{
    float4 Position : SV_POSITION;
    float3 WorldPos : TEXCOORD1;
    float3 Normal : NORMAL;
    float4 Color : COLOR;
    float2 TexCoord : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_Target
{
    float4 textureColor = g_Texture.Sample(g_SamplerState, input.TexCoord);
    return textureColor;
    //float4 textureColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
    if (g_TextureEnable)
    {
        textureColor = g_Texture.Sample(g_SamplerState, input.TexCoord);
    }
    
    float4 finalColor = textureColor * g_Diffuse;
    
    if (g_LightEnable)
    {
        float3 normal = normalize(input.Normal);
        float3 lightDir = normalize(-g_LightDirection.xyz);
        
        float diffuse = max(dot(normal, lightDir), 0.0f);
        
        float4 ambient = g_LightAmbient * g_Ambient;
        float4 diffuseLight = g_LightDiffuse * diffuse;
        
        finalColor = finalColor * (ambient + diffuseLight);
    }
    
    finalColor.a = g_Diffuse.a;
    
    return finalColor;
}