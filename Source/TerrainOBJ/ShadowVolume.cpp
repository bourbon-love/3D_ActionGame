#include "Enemy\enemy.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\player.h"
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
#include "ShadowVolume.h"

void ShadowVolume::Init() {

    m_ModelRenderer = new ModelRenderer();
    m_ModelRenderer->Load("asset\\model\\Field\\Test\\cylinder.obj");

    m_Polygpn2D = new Polygon2D();
    m_Polygpn2D->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
        "asset\\texture\\black.png");
    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");


}

void ShadowVolume::Draw() {

    //return;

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

    Renderer::SetStencilShadowWrite();
    
    m_ModelRenderer->Draw();
    
    Renderer::SetStencilShadowRead();
    Renderer::SetWorldViewProjection2D();
    //陰2Dポリゴン描画
    m_Polygpn2D->Draw();

    Renderer::SetStencilShadowNone();

    Manager::GetScene()->GetGameObject<Camera>()->Draw();
}

void ShadowVolume::Update() {}

void ShadowVolume::Release() {

    m_ModelRenderer->Uninit();
    delete m_ModelRenderer;
    m_Polygpn2D->Release();
    delete m_Polygpn2D;

    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

