#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\manager.h"
#include "FrameWork\polygon.h"
#include "FrameWork\modelRenderer.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"
#include <cstdlib>
#include <cmath>
#include "MapFramework\Terrain.h"
#include "MapFramework\AreaManager.h"
#include "Animation\animationModel.h"
#include "MonkeyFace.h"


void Monkey::Init() {

    m_ModelRenderer = new ModelRenderer();
    m_ModelRenderer->Load("asset\\model\\Monkey\\monkey.obj");

    ModelRenderer::LoadObj("asset\\model\\Monkey\\monkey.obj", &m_ModelObj[0]);
    ModelRenderer::LoadObj("asset\\model\\Monkey\\monkey2.obj", &m_ModelObj[1]);


    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");


}

void Monkey::Draw() {

   

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);


    //Renderer::SetWorldViewProjection2D();

    //マトリクス設定
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y + XM_PI, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

    Renderer::SetWorldMatrix(world);

    m_ModelRenderer->Draw();

}

void Monkey::Update() 
{

    if (Input::GetKeyPress('H')) {
        m_Blend += 0.01f;
    }
    if (Input::GetKeyPress('J')) {
        m_Blend -= 0.01f;
    }

    ID3D11Buffer* vertexBuffer = m_ModelRenderer->GetVertexBuffer();

    //頂点データ書き換え
    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(vertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);

    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    for (int i = 0; i < m_ModelObj[0].VertexNum; i++)
    {
        vertex[i] = m_ModelObj[0].VertexArray[i];

        vertex[i].Position.x = m_ModelObj[0].VertexArray[i].Position.x * (1.0f - m_Blend)
                             + m_ModelObj[1].VertexArray[i].Position.x * m_Blend;
        vertex[i].Position.y = m_ModelObj[0].VertexArray[i].Position.y * (1.0f - m_Blend)
                             + m_ModelObj[1].VertexArray[i].Position.y * m_Blend;
        vertex[i].Position.z = m_ModelObj[0].VertexArray[i].Position.z * (1.0f - m_Blend)
                             + m_ModelObj[1].VertexArray[i].Position.z * m_Blend;

    }

    Renderer::GetDeviceContext()->Unmap(vertexBuffer, 0);
}

void Monkey::Release() 
{
    delete[] m_ModelObj[0].IndexArray;
    delete[] m_ModelObj[0].VertexArray;
    delete[] m_ModelObj[0].SubsetArray;

    delete[] m_ModelObj[1].IndexArray;
    delete[] m_ModelObj[1].VertexArray;
    delete[] m_ModelObj[1].SubsetArray;

    m_ModelRenderer->Uninit();

    delete m_ModelRenderer;

    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

