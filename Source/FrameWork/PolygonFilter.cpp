
// polygon.cpp
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"
#include "PolygonFilter.h"
void PolygonFilter::Init(float x, float y, float width, float height, const char* FileName) {

    // 頂点バッファ作成
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(x, y, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(x + width, y, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(x, y + height, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(x + width, y + height, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);


    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    //テクスチャ
    m_Texture = Texture::Load(FileName);

    // シェーダー読み込み
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "FilterVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "Filter1PS.cso");

    m_Color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
}


void PolygonFilter::Draw() {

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
    material.Diffuse = { m_Color };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);

    UINT offset = 0;

    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);

    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);


    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);


    Renderer::GetDeviceContext()->Draw(4, 0);
}

void PolygonFilter::Update()
{
}

void PolygonFilter::Release() {


    m_VertexBuffer->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
    //m_Texture->Release();     
}
