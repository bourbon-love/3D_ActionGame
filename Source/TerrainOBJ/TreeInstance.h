#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;


class TreeInstance :public GameObject
{
public:
    void Init();
    void Draw();
    void Update();
    void Release();
private:


    ID3D11Buffer* m_VertexBuffer;
    ID3D11Buffer* m_PositionBuffer;

    ID3D11ShaderResourceView* m_PositionSRV;

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    ID3D11ShaderResourceView* m_Texture;

};

