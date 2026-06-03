
// polygon.cpp
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\polygon.h"
#include "FrameWork\texture.h"
void Polygon2D::Init(float x, float y, float width, float height, const char* FileName) {
 
    // 頂点バッファ作成
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(x, y, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

     vertices[1].Position = XMFLOAT3(x+width, y, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

     vertices[2].Position = XMFLOAT3(x, y+height, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

     vertices[3].Position = XMFLOAT3(x+width,y+height, 0.0f);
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
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    m_Color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    m_ForceOpaque = false;
    m_Width = width;
    m_Height = height;
    m_VisibleWidth = width;


}


void Polygon2D::Draw() {
    // 设置 2D 投影
    Renderer::SetWorldViewProjection2D();

    // 禁用深度测试
    Renderer::SetDepthEnable(false);

    ID3D11BlendState* originalBlendState = nullptr;
    float originalBlendFactor[4];
    UINT originalSampleMask;

    if (m_ForceOpaque) {
        // 保存当前混合状态
        Renderer::GetDeviceContext()->OMGetBlendState(&originalBlendState, originalBlendFactor, &originalSampleMask);

        // 禁用混合（完全不透明）
        float noBlendFactor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        Renderer::GetDeviceContext()->OMSetBlendState(nullptr, noBlendFactor, 0xffffffff);
    }

    // 设置输入布局和着色器
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 设置材质
    MATERIAL material{};
    material.Diffuse = m_Color;
    material.TextureEnable = (m_Texture != nullptr);
    Renderer::SetMaterial(material);

    // 设置纹理
    if (m_Texture) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
    }

    // 设置世界矩阵
    XMMATRIX world = XMMatrixIdentity();
    world *= XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    world *= XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    world *= XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    Renderer::SetWorldMatrix(world);

    // 绘制
    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    Renderer::GetDeviceContext()->Draw(4, 0);

    if (m_ForceOpaque && originalBlendState) {
        Renderer::GetDeviceContext()->OMSetBlendState(originalBlendState, originalBlendFactor, originalSampleMask);
        originalBlendState->Release();  
    }

    // 恢复深度测试
    Renderer::SetDepthEnable(true);
}
void Polygon2D::Update()
{
}

void Polygon2D::Release() {


     m_VertexBuffer->Release(); 
     m_InputLayout->Release(); 
     m_VertexShader->Release(); 
     m_PixelShader->Release(); 
     //m_Texture->Release();     
}

// Polygon2D.cpp - SetVisibleWidth()
void Polygon2D::SetVisibleWidth(float width) {
    m_VisibleWidth = width;

    

    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
    float x = SCREEN_WIDTH / 2 - 625.0f;
    float y = SCREEN_HEIGHT - 65.0f;

    float visibleWidth = (width <= 0.0f) ? 0.001f : width;

    VERTEX_3D vertex[4];

    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertex[1].Position = XMFLOAT3(x + m_VisibleWidth, y, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[1].TexCoord = XMFLOAT2(m_VisibleWidth / m_Width, 0.0f);

    vertex[2].Position = XMFLOAT3(x, y + m_Height, 0.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertex[3].Position = XMFLOAT3(x + m_VisibleWidth, y + m_Height, 0.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[3].TexCoord = XMFLOAT2(m_VisibleWidth / m_Width, 1.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = vertex;

    Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer);
}