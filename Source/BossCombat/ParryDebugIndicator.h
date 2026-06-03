// ParryDebugIndicator.h
#pragma once
#include "Framework/gameObject.h"
#include "Framework/Renderer.h"

class ParryDebugIndicator : public GameObject {
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11ShaderResourceView* m_Texture;

    float m_Timer;
    float m_BounceHeight;
    float m_Alpha;
    bool m_IsActive;

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void Show() { m_IsActive = true; m_Alpha = 1.0f; }
    void Hide() { m_IsActive = false; m_Alpha = 0.0f; }
    bool IsActive() const { return m_IsActive; }
};