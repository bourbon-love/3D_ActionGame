#include "FrameWork\main.h"
#include "Enemy\enemy.h"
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
#include "TerrainOBJ\TestObject.h"
#include "FrameWork\texture.h"

void TestObject::Init() {

    m_ModelRenderer = new ModelRenderer();
    //m_ModelRenderer->Load("asset\\model\\Field\\grass\\grass_t.obj");
    //m_ModelRenderer->Load("asset\\model\\Field\\rock\\rockTerrain.obj");
    //m_ModelRenderer->Load("asset\\model\\Field\\sand\\sandTerrain.obj");
    //m_ModelRenderer->Load("asset\\model\\Field\\snow\\snowTerrain.obj");

    m_ModelRenderer->Load("asset\\model\\Field\\Test\\cube.obj");

    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "envMapVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "envMapPS.cso");

    m_EnvTexture = Texture::Load("asset\\model\\sky.jpg");
    m_Quaternion.x = 0.0f;
    m_Quaternion.y = 0.0f;
    m_Quaternion.z = 0.0f;
    m_Quaternion.w = 1.0f;

}

void TestObject::Draw() {

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShaderResources(1, 1, &m_EnvTexture);

    //Renderer::SetWorldViewProjection2D();

    //マトリクス設定
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    //rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y + XM_PI, m_Rotation.z);
    rot = XMMatrixRotationQuaternion(XMLoadFloat4(&m_Quaternion));
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

    Renderer::SetWorldMatrix(world);

    m_ModelRenderer->Draw();
}

void TestObject::Update() 
{
    if (Input::GetKeyPress('U')) {
        m_Position.x -= 0.1f;
        XMVECTOR quat = XMQuaternionRotationRollPitchYaw(0.0f, 0.0f, 0.1f);
        quat = XMQuaternionMultiply(XMLoadFloat4(&m_Quaternion), quat);
        XMStoreFloat4(&m_Quaternion, quat);

    }
  
    if (Input::GetKeyPress('I')) {
        m_Position.x += 0.1f;
        XMVECTOR quat = XMQuaternionRotationRollPitchYaw(0.0f, 0.0f, -0.1f);
        quat = XMQuaternionMultiply(XMLoadFloat4(&m_Quaternion), quat);
        XMStoreFloat4(&m_Quaternion, quat);
    }
  
    if (Input::GetKeyPress('O')) {
        //m_Rotation.z += 0.1f;
        m_Position.z += 0.1f;
        XMVECTOR quat = XMQuaternionRotationRollPitchYaw(0.1f, 0.0f, 0.0f);
        quat = XMQuaternionMultiply(XMLoadFloat4(&m_Quaternion), quat);
        XMStoreFloat4(&m_Quaternion, quat);

    }
  
    if (Input::GetKeyPress('Y')) {
        //m_Rotation.z -= 0.1f;
        m_Position.z -= 0.1f;
        XMVECTOR quat = XMQuaternionRotationRollPitchYaw(-0.1f, 0.0f, 0.0f);
        quat = XMQuaternionMultiply(XMLoadFloat4(&m_Quaternion), quat);
        XMStoreFloat4(&m_Quaternion, quat);

    }
  

}

void TestObject::Release() {

    m_ModelRenderer->Uninit();
    delete m_ModelRenderer;
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

