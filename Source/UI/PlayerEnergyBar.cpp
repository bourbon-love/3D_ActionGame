// ========== PlayerEnergyBar.cpp ==========
#include "PlayerEnergyBar.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\texture.h"

void PlayerEnergyBar::Init() {
    m_CurrentEnergy = 100.0f;
    m_MaxEnergy = 100.0f;

    // 创建顶点缓冲
    VERTEX_3D vertices[8];

    for (int i = 0; i < 8; i++) {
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

    // 加载纹理（可以用不同的或复用血条纹理）
    m_BackgroundTexture = Texture::Load("asset\\texture\\lifebar2.png");
    m_ForegroundTexture = Texture::Load("asset\\texture\\magicbar.png");

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    printf(" PlayerEnergyBar initialized\n");
}

void PlayerEnergyBar::Draw() {
    float energyRatio = (m_MaxEnergy > 0) ? m_CurrentEnergy / m_MaxEnergy : 0.0f;

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    //  位置：血条下方
    float x = 50.0f;
    float y = 85.0f;              // 血条(50 + 30 + 5间距)
    float width = 300.0f;
    float height = 25.0f;         // 稍窄一点

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 背景（深色）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(0.2f, 0.2f, 0.3f, 0.9f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[1].Position = XMFLOAT3(x + width, y, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(0.2f, 0.2f, 0.3f, 0.9f);
    vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[2].Position = XMFLOAT3(x, y + height, 0.0f);
    vertex[2].Diffuse = XMFLOAT4(0.2f, 0.2f, 0.3f, 0.9f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[3].Position = XMFLOAT3(x + width, y + height, 0.0f);
    vertex[3].Diffuse = XMFLOAT4(0.2f, 0.2f, 0.3f, 0.9f);
    vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 前景（能量条 - 青蓝色）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float fgWidth = width * energyRatio;
    XMFLOAT4 energyColor(0.2f, 0.7f, 1.0f, 1.0f);  // 青蓝色

    vertex[4].Position = XMFLOAT3(x, y, 0.0f);
    vertex[4].Diffuse = energyColor;
    vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[4].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[5].Position = XMFLOAT3(x + fgWidth, y, 0.0f);
    vertex[5].Diffuse = energyColor;
    vertex[5].TexCoord = XMFLOAT2(energyRatio, 0.0f);
    vertex[5].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[6].Position = XMFLOAT3(x, y + height, 0.0f);
    vertex[6].Diffuse = energyColor;
    vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[6].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[7].Position = XMFLOAT3(x + fgWidth, y + height, 0.0f);
    vertex[7].Diffuse = energyColor;
    vertex[7].TexCoord = XMFLOAT2(energyRatio, 1.0f);
    vertex[7].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 渲染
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
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_BackgroundTexture);
    Renderer::GetDeviceContext()->Draw(4, 0);

    if (energyRatio > 0.0f) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_ForegroundTexture);
        Renderer::GetDeviceContext()->Draw(4, 4);
    }

    Renderer::SetDepthEnable(true);
}

void PlayerEnergyBar::Update() {}

void PlayerEnergyBar::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void PlayerEnergyBar::SetEnergy(float current, float max) {
    m_CurrentEnergy = current;
    m_MaxEnergy = max;

    if (m_CurrentEnergy < 0) m_CurrentEnergy = 0;
    if (m_CurrentEnergy > m_MaxEnergy) m_CurrentEnergy = m_MaxEnergy;
}

void PlayerEnergyBar::SetScreenPosition(float x, float y) {}
void PlayerEnergyBar::SetSize(float width, float height) {}