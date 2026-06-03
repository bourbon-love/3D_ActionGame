// AttackWarning.h
#pragma once
#include "Framework/gameObject.h"
#include <FrameWork/Renderer.h>

enum class WarningShape {
    CIRCLE,      // 圆形（跳跃攻击、AOE）
    CONE,        // 扇形（前方挥砍）
    RECTANGLE,   // 矩形（冲锋路径）
    LINE         // 直线（激光）
};

class AttackWarning : public GameObject {
protected:
    WarningShape m_Shape;
    float m_Duration;           // 警示持续时间
    float m_Timer;              // 计时器
    float m_Alpha;              // 透明度
    Vector3 m_Color;            // 颜色 (RGB)
    bool m_IsFading;            // 是否正在淡出
    float m_PulseSpeed;         // 脉动速度
    float m_Radius;
    bool m_MeshGenerated;
    // 渲染资源
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11ShaderResourceView* m_Texture;  

    // 网格数据
    std::vector<VERTEX_3D> m_Vertices;
    int m_VertexCount;

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 通用设置
    void SetDuration(float duration) { m_Duration = duration; }
    void SetColor(const Vector3& color) {
        m_Color = color;
        if (m_MeshGenerated) {
            GenerateMesh();  // 重新生成网格
        }
    }    void SetRadius(float radius) { m_Radius = radius; }
    void FadeOut();

    // 子类实现的网格生成
    virtual void GenerateMesh() = 0;
};