// ========== BossHealthBar.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
#include <string>

using namespace DirectX;

class BossHealthBar : public GameObject {
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11ShaderResourceView* m_BackgroundTexture;
    ID3D11ShaderResourceView* m_ForegroundTexture;

    int m_CurrentHealth;
    int m_MaxHealth;
    std::string m_BossName;
    bool m_IsVisible;
    float m_Alpha;

    bool m_IsAnimating;           // 是否在播放动画
    float m_GrowthProgress;       // 增长进度 (0.0 - 1.0)
    float m_GrowthSpeed;          // 增长速度

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void SetHealth(int current, int max);
    void SetBossName(const std::string& name);

    void Show();                  // 显示（带增长动画）
    void Hide();                  // 隐藏
    void ShowInstant();           // 立即显示（无动画）
    void SetAlpha(float alpha) { m_Alpha = alpha; }

    bool IsVisible() const { return m_IsVisible; }
    bool IsAnimating() const { return m_IsAnimating; }
};