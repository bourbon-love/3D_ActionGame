#pragma once
#include  "Framework\gameObject.h"
#include  <string>



class Rock :public GameObject
{
protected:
   
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ModelRenderer* m_ModelRenderer[2];

public:
    void Init();
    void Draw();
    void Update();
    void Release();

 

};
