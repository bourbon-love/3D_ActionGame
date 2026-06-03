

// polygon.cpp
#include "FrameWork\polygon.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\explosion.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"
#include "TreeInstance.h"
#include "MapFramework\Terrain.h"


void TreeInstance::Init() {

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
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    //bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);


    m_Texture = Texture::Load("asset\\texture\\tree.png");

    {
        Vector3* position = new Vector3[1000]{};
        Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();

        for (int i = 0; i < 1000; i++)
        {
            position[i].x = (float)rand() / 1000.0f * 100.0f - 50.0f;
            position[i].z = (float)rand() / 1000.0f * 100.0f - 50.0f;
            position[i].y = terrain->GetHeightAt(position[i].x, position[i].z);
            

        }

        D3D11_BUFFER_DESC bd{};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(VERTEX_3D) * 1000;
        bd.StructureByteStride = sizeof(Vector3);
        bd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        bd.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        bd.CPUAccessFlags = 0;

        D3D11_SUBRESOURCE_DATA initData{};
        initData.pSysMem = position;

        Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_PositionBuffer);

        delete[]  position;


        D3D11_SHADER_RESOURCE_VIEW_DESC srvd{};
        srvd.Format = DXGI_FORMAT_UNKNOWN;
        srvd.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        srvd.Buffer.FirstElement = 0;
        srvd.Buffer.NumElements = 1000;

        Renderer::GetDevice()->CreateShaderResourceView(m_PositionBuffer, &srvd, &m_PositionSRV);

    }
    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "TreeVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "TreePS.cso");

}

void TreeInstance::Draw() {

    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();

    ////視錐台カリング
    //if (!camera->CheckView(m_Position, 2.0f * m_Scale.x)) return;

    ////距離カリング
    //Vector3 cameraPos = camera->GetPosition();

    //float lenght = (m_Position - cameraPos).length();

    //if (lenght > 20.0f) return;

    //float alpha = (20.0f - lenght) / 20;
    float alpha = 1.0f;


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

    Renderer::GetDeviceContext()->VSSetShaderResources(2, 1, &m_PositionSRV);

    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    //Renderer::SetDepthEnable(false);

    Renderer::GetDeviceContext()->DrawInstanced(4, 1000, 0, 0);

    //Renderer::SetDepthEnable(true);

}

void TreeInstance::Update()
{
}

void TreeInstance::Release() {


    m_VertexBuffer->Release();
    m_PositionBuffer->Release();
    m_PositionSRV->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
    // m_Texture->Release();
}
