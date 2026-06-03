// ========== Interface.cpp - 完整修复版本 ==========
#include "UI\Interface.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\polygon.h"
#include "FrameWork\texture.h"

void Interface::Init() {
    VERTEX_3D vertices[4];

    for (int i = 0; i < 4; i++) {
        vertices[i].Position = XMFLOAT3(0.0f, 0.0f, 0.0f);
        vertices[i].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
        vertices[i].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertices[i].TexCoord = XMFLOAT2(0.0f, 0.0f);
    }

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_DYNAMIC;  
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;  

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 加载纹理
    m_Texture = Texture::Load("asset\\texture\\interface.png");

    if (!m_Texture) {
        printf(" Interface texture failed to load!\n");
    }

    // 加载Shader
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    printf(" Interface initialized\n");
}

// ========== Interface.cpp - Draw() 铺满屏幕版本 ==========

void Interface::Draw() {
    if (!m_Visible) return;


    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    float x = 0.0f;
    float y = 0.0f;
    float width = SCREEN_WIDTH;   
    float height = SCREEN_HEIGHT; 

    // 左上角
    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f); 
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右上角
    vertex[1].Position = XMFLOAT3(x + width, y, 0.0f);
    vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 左下角
    vertex[2].Position = XMFLOAT3(x, y + height, 0.0f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右下角
    vertex[3].Position = XMFLOAT3(x + width, y + height, 0.0f);
    vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
    vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 渲染设置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Renderer::SetDepthEnable(false);

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Renderer::SetWorldViewProjection2D();

    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    MATERIAL material{};
    material.Diffuse = { 1.0f, 1.0f, 1.0f, 1.0f };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;

    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    Renderer::GetDeviceContext()->Draw(4, 0);

    Renderer::SetDepthEnable(true);
}
void Interface::Update() {
    // 可以添加动画或交互逻辑
}

void Interface::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}