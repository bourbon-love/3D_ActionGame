// ========== PlayerHealthBar.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"

using namespace DirectX;

class PlayerHealthBar : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    void SetHealth(int current, int max);
    void SetScreenPosition(float x, float y);  // 屏幕坐标（0-1范围）
    void SetSize(float width, float height);   // 屏幕相对大小

private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_BackgroundTexture;
    ID3D11ShaderResourceView* m_ForegroundTexture;

    int m_CurrentHealth;
    int m_MaxHealth;

    // 屏幕位置（归一化坐标 0-1）
    float m_ScreenX;
    float m_ScreenY;
    float m_Width;
    float m_Height;

    void UpdateVertexBuffer();
};