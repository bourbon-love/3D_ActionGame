#pragma once
#include  "Framework\gameObject.h"
#include "FrameWork\modelRenderer.h"



class ShadowVolume :public GameObject
{
protected:

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ModelRenderer* m_ModelRenderer;

    class Polygon2D* m_Polygpn2D;
public:
    void Init();
    void Draw();
    void Update();
    void Release();



};
