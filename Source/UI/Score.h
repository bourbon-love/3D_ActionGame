#pragma once

// polygon.h
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

class Score :public GameObject
{
public:
    void Init();
    void Draw();
    void Update();
    void Release();

    void Add(int value) { m_Total += value; }
    int  Get() const { return m_Total; }

    static void   Reset() { m_Total = 0; }
    static int    GetTotal() { return m_Total; }
private:
    int m_Value;
    static int    m_Total;
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    ID3D11ShaderResourceView* m_Texture;

};






