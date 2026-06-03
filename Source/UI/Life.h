#pragma once

// polygon.h
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

class LIFE :public GameObject
{
public:
    void Init();
    void Draw();
    void Update();
    void Release();

    void Add(int value) { m_Value += value; }
    int  Get() const { return m_Value; }

private:
    int m_Value;
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    ID3D11ShaderResourceView* m_Texture;

};
