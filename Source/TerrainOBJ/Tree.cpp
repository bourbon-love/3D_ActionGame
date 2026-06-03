

// polygon.cpp
#include "FrameWork\polygon.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\explosion.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"
#include "TerrainOBJ\tree.h"


void Tree::Init() {

    // 頂点バッファ作成
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(-2.0f, 6.0f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(2.0f, 6.0f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-2.0f, 0.0f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(2.0f, 0.0f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);


    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);


    m_Texture = Texture::Load("asset\\texture\\tree.png");

    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

}

void Tree::Draw() {

    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();

    //視錐台カリング
    if (!camera->CheckView(m_Position,2.0f*m_Scale.x)) return;

    //距離カリング
    Vector3 cameraPos = camera->GetPosition();

    float lenght = (m_Position - cameraPos).length();

    if (lenght > 20.0f) return;

    float alpha = (20.0f - lenght) / 20;
    

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);


    //Renderer::SetWorldViewProjection2D();
     //マトリクス設定
    //Camera* camera = Manager::GetScene()->GetGameObject<Camera>();

    XMMATRIX view = camera->GetViewMatrix();

    //viewの逆行列
    XMMATRIX  invView;

    invView = XMMatrixInverse(nullptr, view);
    invView.r[3].m128_f32[0] = 0.0f;
    invView.r[3].m128_f32[1] = 0.0f;
    invView.r[3].m128_f32[2] = 0.0f;


    //マトリクス設定
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    //rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y , m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * invView * trans;

    Renderer::SetWorldMatrix(world);

    MATERIAL material{};
    material.Diffuse = { 1.0f,1.0f,1.0f,alpha };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);

    UINT offset = 0;

    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);

    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);


    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    //Renderer::SetDepthEnable(false);

    Renderer::GetDeviceContext()->Draw(4, 0);

    //Renderer::SetDepthEnable(true);

}

void Tree::Update()
{
}

void Tree::Release() {


    m_VertexBuffer->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
    // m_Texture->Release();
}
