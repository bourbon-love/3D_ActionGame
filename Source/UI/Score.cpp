#include "UI\score.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\polygon.h"
#include "FrameWork\texture.h"


int Score::m_Total = 0;

void Score::Init() {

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
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    //テクスチャ
    m_Texture = Texture::Load("asset\\texture\\numb1.png");

    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    m_Value = m_Total;
}


void Score::Draw() {


    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Renderer::SetWorldViewProjection2D();

    //マトリクス設定
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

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

    int value = m_Value;
    int digitCount = (value == 0) ? 1 : (int)log10(value) + 1;
    for (int i = 0; i < digitCount; i++) {
    //頂点データ書き換え
    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()
        ->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;


        float x = 50.0f * (4-1) - 50.0f * i;
        float y = 0.0f;
        float w = 50.0f;
        float h = 50.0f;

        int num = value % 10;

        value /= 10;
        float tw = 1.0f / 5;
        float th = 1.0f / 4;
        float tx = (num % 5) * tw;
        float ty = (num / 5) * th;


        vertex[0].Position = XMFLOAT3(x, y, 0.0f);
        vertex[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertex[0].TexCoord = XMFLOAT2(tx, ty);

        vertex[1].Position = XMFLOAT3(x + w, y, 0.0f);
        vertex[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertex[1].TexCoord = XMFLOAT2(tx + tw, ty);

        vertex[2].Position = XMFLOAT3(x, y + h, 0.0f);
        vertex[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertex[2].TexCoord = XMFLOAT2(tx, ty + th);

        vertex[3].Position = XMFLOAT3(x + w, y + h, 0.0f);
        vertex[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertex[3].TexCoord = XMFLOAT2(tx + tw, ty + th);

        Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
        Renderer::GetDeviceContext()->Draw(4, 0);

    }
}
void Score::Update()
{
    m_Value = m_Total;
}

void Score::Release() {


    m_VertexBuffer->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
    //m_Texture->Release();     
}


