// TitleBackground.h 
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"

using namespace DirectX;

//  波纹类型
enum RippleType {
    RIPPLE_SNOWFLAKE = 0,  // 雪花融化：小而细密
    RIPPLE_CLICK = 1,      // 普通点击：中等
    RIPPLE_BUTTON = 2      // 按钮点击：大而强烈
};

//  单个波纹数据
struct Ripple {
    XMFLOAT2 center;       // UV坐标 (0-1)
    float time;            // 当前时间
    float maxTime;         // 最大持续时间
    RippleType type;       // 波纹类型
    float strength;        // 基础强度
    float radius;          // 影响半径
    float frequency;       // 波纹频率
    bool active;           // 是否活跃
};

//  Shader常量缓冲区结构
struct RippleConstantBuffer {
    XMFLOAT4 rippleData[12];     // xy=center, z=time, w=maxTime
    XMFLOAT4 rippleControl;      // x=count, y=ambientTime, z=unused, w=unused
    XMFLOAT4 rippleParams[12];   // x=type, y=strength, z=radius, w=frequency
};

class TitleBackground : public GameObject
{
public:
    void Init(float worldWidth, float worldHeight, const char* texturePath);
    void Init(){}
    void Draw() override;
    void Update() override;
    void Release() override;

    void SetColor(XMFLOAT4 color) { m_Color = color; }

    //  添加波纹
    void AddRipple(float worldX, float worldY, RippleType type);
    void AddRipple(XMFLOAT2 uvCoord, RippleType type);  // 直接用UV坐标

    //  工具函数：世界坐标转UV坐标
    XMFLOAT2 WorldToUV(float worldX, float worldY);

private:
    // 渲染资源
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_Texture;
    XMFLOAT4 m_Color;

    //  波纹系统
    static const int MAX_RIPPLES = 12;
    Ripple m_Ripples[MAX_RIPPLES];
    ID3D11Buffer* m_RippleConstantBuffer;  // Shader常量缓冲区

    float m_AmbientWaveTime;  // 背景波动时间
    float m_WorldWidth;       // 用于坐标转换
    float m_WorldHeight;

    void UpdateRipples(float deltaTime);
    void UpdateRippleConstantBuffer();
    void CreateRippleConstantBuffer();
    int FindFreeRippleSlot();
};