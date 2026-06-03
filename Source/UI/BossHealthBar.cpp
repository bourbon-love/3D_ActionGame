// ========== BossHealthBar.cpp ==========
#include "BossHealthBar.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"
#include <cmath>

void BossHealthBar::Init() {
    m_CurrentHealth = 1000;
    m_MaxHealth = 1000;
    m_BossName = "BOSS";
    m_IsVisible = false;
    m_Alpha = 1.0f;

    // 初始化增长动画参数
    m_IsAnimating = false;
    m_GrowthProgress = 0.0f;
    m_GrowthSpeed = 2.0f;  // 增长速度（每秒进度增加量，2.0 = 0.5秒完成）

    // 创建顶点缓冲
    VERTEX_3D vertices[8];

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(VERTEX_3D) * 8;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    m_BackgroundTexture = Texture::Load("asset\\texture\\lifebar2.png");
    m_ForegroundTexture = Texture::Load("asset\\texture\\lifebar1.png");

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    printf("[BossHealthBar] Initialized (hidden, ready to grow)\n");
}

void BossHealthBar::Update() {
    //  更新增长动画
    if (m_IsAnimating) {
        m_GrowthProgress += m_GrowthSpeed * Manager::GetDeltaTime();

        if (m_GrowthProgress >= 1.0f) {
            m_GrowthProgress = 1.0f;
            m_IsAnimating = false;
            printf("[BossHealthBar] Growth animation complete!\n");
        }
    }
}

void BossHealthBar::Draw() {
    if (GetDestroy()) return;
    if (!m_IsVisible) return;
    if (m_Alpha <= 0.0f) return;
    
    float healthRatio = (m_MaxHealth > 0) ? (float)m_CurrentHealth / (float)m_MaxHealth : 0.0f;

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 屏幕坐标配置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float barWidth = 700.0f;
    float barHeight = 30.0f;

    float x = (1920.0f - barWidth) / 2.0f - 300.0f;  // 固定位置
    float y = 650.0f;

    //  应用增长动画到背景宽度
    float currentBarWidth = barWidth;
    if (m_IsAnimating) {
        // 使用 easeOutCubic 缓动函数
        float t = m_GrowthProgress;
        float eased = 1.0f - powf(1.0f - t, 3.0f);
        currentBarWidth = barWidth * eased;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 背景顶点（应用增长动画）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    XMFLOAT4 bgColor(0.3f, 0.05f, 0.05f, 0.9f * m_Alpha);

    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[0].Diffuse = bgColor;
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[1].Position = XMFLOAT3(x + currentBarWidth, y, 0.0f);  // ⬅️ 使用动画宽度
    vertex[1].TexCoord = XMFLOAT2(m_IsAnimating ? m_GrowthProgress : 1.0f, 0.0f);
    vertex[1].Diffuse = bgColor;
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[2].Position = XMFLOAT3(x, y + barHeight, 0.0f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[2].Diffuse = bgColor;
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[3].Position = XMFLOAT3(x + currentBarWidth, y + barHeight, 0.0f);  // ⬅️ 使用动画宽度
    vertex[3].TexCoord = XMFLOAT2(m_IsAnimating ? m_GrowthProgress : 1.0f, 1.0f);
    vertex[3].Diffuse = bgColor;
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 前景顶点（血量也受增长动画影响）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float fgWidth = currentBarWidth * healthRatio;  

	XMFLOAT4 bossColor{ 1.0f, 0.0f, 0.0f, 1.0f * m_Alpha };
   

    float texCoordX = m_IsAnimating ? (healthRatio * m_GrowthProgress) : healthRatio;

    vertex[4].Position = XMFLOAT3(x, y, 0.0f);
    vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[4].Diffuse = bossColor;
    vertex[4].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[5].Position = XMFLOAT3(x + fgWidth, y, 0.0f);  // ⬅️ 使用动画宽度
    vertex[5].TexCoord = XMFLOAT2(texCoordX, 0.0f);
    vertex[5].Diffuse = bossColor;
    vertex[5].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[6].Position = XMFLOAT3(x, y + barHeight, 0.0f);
    vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[6].Diffuse = bossColor;
    vertex[6].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[7].Position = XMFLOAT3(x + fgWidth, y + barHeight, 0.0f);  // ⬅️ 使用动画宽度
    vertex[7].TexCoord = XMFLOAT2(texCoordX, 1.0f);
    vertex[7].Diffuse = bossColor;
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

    // 绘制背景
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_BackgroundTexture);
    Renderer::GetDeviceContext()->Draw(4, 0);

    // 绘制前景
    if (healthRatio > 0.0f && fgWidth > 0.0f) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_ForegroundTexture);
        Renderer::GetDeviceContext()->Draw(4, 4);
    }

    Renderer::SetDepthEnable(true);
}

void BossHealthBar::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void BossHealthBar::SetHealth(int current, int max) {
    m_CurrentHealth = current;
    m_MaxHealth = max;
    if (m_CurrentHealth < 0) m_CurrentHealth = 0;
    if (m_CurrentHealth > m_MaxHealth) m_CurrentHealth = m_MaxHealth;
}

void BossHealthBar::SetBossName(const std::string& name) {
    m_BossName = name;
}

void BossHealthBar::Show() {
    if (m_IsVisible && !m_IsAnimating) {
        return;  
    }

    m_IsVisible = true;
    m_IsAnimating = true;
    m_GrowthProgress = 0.0f;

}

void BossHealthBar::Hide() {
    m_IsVisible = false;
    m_IsAnimating = false;
    m_GrowthProgress = 0.0f;

    printf("[BossHealthBar] Hidden\n");
}

void BossHealthBar::ShowInstant() {
    m_IsVisible = true;
    m_IsAnimating = false;
    m_GrowthProgress = 1.0f;

    printf("[BossHealthBar] Shown instantly (no animation)\n");
}