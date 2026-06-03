#pragma once
// polygon.h
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

class Polygon2D : public GameObject
{
public:
    void Init() {}
    void Init(float x, float y, float width, float height, const char* FileName);
    void Draw();
    void Update();
    void Release();

    void SetColor(XMFLOAT4 color) { m_Color = color; }

    float GetWidth() const { return m_Width; }
    float GetHeight() const { return m_Height; }
    void SetForceOpaque(bool opaque) { m_ForceOpaque = opaque; }
    void SetVisibleWidth(float width);
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    ID3D11ShaderResourceView* m_Texture;
    XMFLOAT4 m_Color;
    bool m_ForceOpaque;
    float m_Width;
    float m_Height;
    float m_VisibleWidth;

};
