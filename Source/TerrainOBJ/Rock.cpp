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
#include "TerrainOBJ\shadow.h"
#include "UI\healthBar.h"
#include "Collision\SphereCollider.h" 
#include "MapFramework\Terrain.h"
#include "MapFramework\AreaManager.h"
#include "Animation\animationModel.h"
#include "TerrainOBJ\rock.h"

void Rock::Init() {

    m_ModelRenderer[0] = new ModelRenderer();
   m_ModelRenderer[0]->Load("asset\\model\\Field\\rock_0.obj");
    
    m_ModelRenderer[1] = new ModelRenderer();
   m_ModelRenderer[1]->Load("asset\\model\\Field\\rock_1.obj");
    
    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

   
}

void Rock::Draw() {

    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();


    //LOD
    int lod;
    Vector3 cameraPos = camera->GetPosition();

    float lenght = (m_Position - cameraPos).length();

    if (lenght > 20.0f) lod = 0;
    else lod = 1;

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

    m_ModelRenderer[lod]->Draw();

}

void Rock::Update(){}

void Rock::Release() {

    m_ModelRenderer[0]->Uninit();
    m_ModelRenderer[1]->Uninit();

    delete m_ModelRenderer[0];
    delete m_ModelRenderer[1];

    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

