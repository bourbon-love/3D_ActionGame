#pragma once
#include  "Framework\gameObject.h"
#include  "FrameWork\modelRenderer.h"



class Monkey :public GameObject
{
protected:

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ModelRenderer* m_ModelRenderer;

    MODEL_OBJ m_ModelObj[2];

    float m_Blend = 0.0f;
public:
    void Init();
    void Draw();
    void Update();
    void Release();



};
