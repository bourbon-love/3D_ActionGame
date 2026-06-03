// ========== BossHealthBar.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
#include <string>

using namespace DirectX;

class BossDefenceBar : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    void SetDefense(int current, int max);
    void SetBossName(const std::string& name);
    void Show(float delay);
	void ShowInstant();
    void Hide();
    void SetAlpha(float alpha) { m_Alpha = alpha; }
    bool IsVisible() const { return m_IsVisible; }
    bool IsAnimating() const { return m_IsAnimating; }
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_BackgroundTexture;
    ID3D11ShaderResourceView* m_ForegroundTexture;

    int m_CurrentDefense;
    int m_MaxDefense;
    std::string m_BossName;
    bool m_IsVisible;
    float m_Alpha;
    bool m_IsAnimating;
    float m_GrowthProgress;
    float m_GrowthSpeed;
    float m_AnimationDelay;
    float m_DelayTimer;
    // 屏幕底部居中
    static constexpr float SCREEN_X = 0.5f;   // 中心
    static constexpr float SCREEN_Y = 0.92f;  // 距底部8%
    static constexpr float WIDTH = 0.6f;      // 宽度60%
    static constexpr float HEIGHT = 0.04f;    // 高度4%
};