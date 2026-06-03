#pragma once
#pragma once
#include  "Framework\gameObject.h"

class Sky :public GameObject
{
private:
    class ModelRenderer* m_ModelRenderer;
    class AnimationModel* m_AnimationModel;

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    Vector3 m_Velocity{ 0.0f,0.0f,0.0f };
public:
    void Init();
    void Draw();
    void Update();
    void Release();
};
