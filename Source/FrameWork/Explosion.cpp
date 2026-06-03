

// polygon.cpp
#include "FrameWork\polygon.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\explosion.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"
void Explosion::Init() {

    // 頂点バッファ作成
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(-1.0f, 1.0f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(1.0f, 1.0f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-1.0f, -1.0f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(1.0f, -1.0f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);


    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(VERTEX_3D)*4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    
    m_Texture=Texture::Load("asset\\texture\\explosion 1.png");

    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    m_Frame = 0;
}

void Explosion::Draw() {

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()
        ->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    float tw = 1.0f / 4;
    float th = 1.0f / 4;
    float tx = (m_Frame % 4) * tw;
    float ty = (m_Frame / 4) * th;


    vertex[0].Position = XMFLOAT3(-1.0f, 1.0f, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[0].TexCoord = XMFLOAT2(tx, ty);

    vertex[1].Position = XMFLOAT3(1.0f, 1.0f, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[1].TexCoord = XMFLOAT2(tx+tw, ty);

    vertex[2].Position = XMFLOAT3(-1.0f, -1.0f, 0.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[2].TexCoord = XMFLOAT2(tx, ty+th);

    vertex[3].Position = XMFLOAT3(1.0f, -1.0f, 0.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[3].TexCoord = XMFLOAT2(tx+tw, ty+th);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);


    //Renderer::SetWorldViewProjection2D();
     //マトリクス設定
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();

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
    material.Diffuse = { 1.0f,1.0f,1.0f,1.0f };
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

void Explosion::Update()
{

    m_Frame++;
    if (m_Frame >= 16)
        SetDestroy();
}

void Explosion::Release() {


    m_VertexBuffer->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
   // m_Texture->Release();
}
