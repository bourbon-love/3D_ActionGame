#pragma once
#include  "Framework\gameObject.h"
#include  <string>
#include "FrameWork\modelRenderer.h"



class TestObject :public GameObject
{
protected:

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ModelRenderer* m_ModelRenderer;

    ID3D11ShaderResourceView* m_EnvTexture{};

    XMFLOAT4 m_Quaternion;
public:
    void Init();
    void Draw();
    void Update();
    void Release();



};
