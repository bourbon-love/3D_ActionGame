// ========== PlayerHealthBar.cpp  ==========
#include "PlayerHealthBar.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\texture.h"

void PlayerHealthBar::Init() {
    m_CurrentHealth = 100;
    m_MaxHealth = 100;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 创建顶点缓冲（8个顶点：背景4个+前景4个）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    VERTEX_3D vertices[8];

    for (int i = 0; i < 8; i++) {
        vertices[i].Position = XMFLOAT3(0.0f, 0.0f, 0.0f);
        vertices[i].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
        vertices[i].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        vertices[i].TexCoord = XMFLOAT2(0.0f, 0.0f);
    }

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_DYNAMIC;  //  动态更新
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 加载纹理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_BackgroundTexture = Texture::Load("asset\\texture\\lifebar2.png");
    m_ForegroundTexture = Texture::Load("asset\\texture\\lifebar1.png");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 加载Shader
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    printf(" PlayerHealthBar initialized\n");
}

void PlayerHealthBar::Draw() {
    float healthRatio = (m_MaxHealth > 0) ? (float)m_CurrentHealth / (float)m_MaxHealth : 0.0f;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新顶点数据
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    //  屏幕像素坐标（左上角）
    float x = 50.0f;              // 距离左边50像素
    float y = 50.0f;              // 距离上边50像素
    float width = 300.0f;         // 宽度300像素
    float height = 30.0f;         // 高度30像素

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 背景（灰色底）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.9f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[1].Position = XMFLOAT3(x + width, y, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.9f);
    vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[2].Position = XMFLOAT3(x, y + height, 0.0f);
    vertex[2].Diffuse = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.9f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[3].Position = XMFLOAT3(x + width, y + height, 0.0f);
    vertex[3].Diffuse = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.9f);
    vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 前景（血量条 - 颜色渐变）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float fgWidth = width * healthRatio;

    // 颜色渐变：满血绿色 → 半血黄色 → 低血红色
    float red = (healthRatio < 0.5f) ? 1.0f : (1.0f - healthRatio) * 2.0f;
    float green = (healthRatio > 0.5f) ? 1.0f : healthRatio * 2.0f;
    XMFLOAT4 healthColor(red, green, 0.0f, 1.0f);

    vertex[4].Position = XMFLOAT3(x, y, 0.0f);
    vertex[4].Diffuse = healthColor;
    vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[4].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[5].Position = XMFLOAT3(x + fgWidth, y, 0.0f);
    vertex[5].Diffuse = healthColor;
    vertex[5].TexCoord = XMFLOAT2(healthRatio, 0.0f);
    vertex[5].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[6].Position = XMFLOAT3(x, y + height, 0.0f);
    vertex[6].Diffuse = healthColor;
    vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[6].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[7].Position = XMFLOAT3(x + fgWidth, y + height, 0.0f);
    vertex[7].Diffuse = healthColor;
    vertex[7].TexCoord = XMFLOAT2(healthRatio, 1.0f);
    vertex[7].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 设置渲染状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Renderer::SetDepthEnable(false);

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Renderer::SetWorldViewProjection2D();

    //  使用单位矩阵（顶点已经是屏幕坐标）
    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    MATERIAL material{};
    material.Diffuse = { 1.0f, 1.0f, 1.0f, 1.0f };
    material.TextureEnable = true;  //  启用纹理
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;

    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 绘制背景
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_BackgroundTexture);
    Renderer::GetDeviceContext()->Draw(4, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 绘制前景（血量）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (healthRatio > 0.0f) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_ForegroundTexture);
        Renderer::GetDeviceContext()->Draw(4, 4);
    }

    Renderer::SetDepthEnable(true);
}

void PlayerHealthBar::Update() {
    // 玩家血条固定位置，无需更新
}

void PlayerHealthBar::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void PlayerHealthBar::SetHealth(int current, int max) {
    m_CurrentHealth = current;
    m_MaxHealth = max;

    if (m_CurrentHealth < 0) m_CurrentHealth = 0;
    if (m_CurrentHealth > m_MaxHealth) m_CurrentHealth = m_MaxHealth;
}

void PlayerHealthBar::SetScreenPosition(float x, float y) {
    // 预留接口（暂时不用）
}

void PlayerHealthBar::SetSize(float width, float height) {
    // 预留接口（暂时不用）
}