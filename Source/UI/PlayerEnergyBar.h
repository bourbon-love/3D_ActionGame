// ========== PlayerEnergyBar.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"

using namespace DirectX;

class PlayerEnergyBar : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    void SetEnergy(float current, float max);
    void SetScreenPosition(float x, float y);
    void SetSize(float width, float height);

private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_BackgroundTexture;
    ID3D11ShaderResourceView* m_ForegroundTexture;

    float m_CurrentEnergy;
    float m_MaxEnergy;

    float m_ScreenX;
    float m_ScreenY;
    float m_Width;
    float m_Height;
};