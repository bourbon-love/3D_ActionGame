// ========== BossDefenceBar.cpp ==========
#include "BossDefenceBar.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"
#include <cmath>

void BossDefenceBar::Init() {
    m_CurrentDefense = 50;
    m_MaxDefense = 50;
    m_BossName = "BOSS";
    m_IsVisible = false;
    m_Alpha = 1.0f;

    m_IsAnimating = false;
    m_GrowthProgress = 0.0f;
    m_GrowthSpeed = 2.0f;
    m_AnimationDelay = 0.0f;
    m_DelayTimer = 0.0f;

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
    m_ForegroundTexture = Texture::Load("asset\\texture\\marble.png");

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

}

void BossDefenceBar::Update() {
    //处理延迟
    if (m_AnimationDelay > 0.0f) {
        m_DelayTimer += Manager::GetDeltaTime();

        if (m_DelayTimer >= m_AnimationDelay) {
            m_AnimationDelay = 0.0f;
            m_DelayTimer = 0.0f;
            m_IsAnimating = true;
            printf("[BossDefenceBar] Delay complete, starting growth!\n");
        }
        return;
    }

    // 更新增长动画
    if (m_IsAnimating) {
        m_GrowthProgress += m_GrowthSpeed * Manager::GetDeltaTime();

        if (m_GrowthProgress >= 1.0f) {
            m_GrowthProgress = 1.0f;
            m_IsAnimating = false;
            printf("[BossDefenceBar] Growth animation complete!\n");
        }
    }
}

void BossDefenceBar::Draw() {
    if (GetDestroy()) return;
    if (!m_IsVisible) return;
    if (m_Alpha <= 0.0f) return;
    if (m_AnimationDelay > 0.0f) {
        return;
    }
    if (m_GrowthProgress <= 0.0f && !m_IsAnimating) {
        return;
    }
    float defenseRatio = (m_MaxDefense > 0) ? (float)m_CurrentDefense / (float)m_MaxDefense : 0.0f;

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 屏幕坐标配置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float barWidth = 700.0f;
    float barHeight = 20.0f;

    float x = (1920.0f - barWidth) / 2.0f - 300.0f;  // 固定位置
    float y = 630.0f;  // 在血条下方

    //  应用增长动画到背景宽度
    float currentBarWidth = barWidth;
    if (m_IsAnimating) {
        float t = m_GrowthProgress;
        float eased = 1.0f - powf(1.0f - t, 3.0f);
        currentBarWidth = barWidth * eased;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 背景顶点
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    XMFLOAT4 bgColor(0.05f, 0.05f, 0.3f, 0.9f * m_Alpha);

    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[0].Diffuse = bgColor;
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[1].Position = XMFLOAT3(x + currentBarWidth, y, 0.0f);
    vertex[1].TexCoord = XMFLOAT2(m_IsAnimating ? m_GrowthProgress : 1.0f, 0.0f);
    vertex[1].Diffuse = bgColor;
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[2].Position = XMFLOAT3(x, y + barHeight, 0.0f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[2].Diffuse = bgColor;
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[3].Position = XMFLOAT3(x + currentBarWidth, y + barHeight, 0.0f);
    vertex[3].TexCoord = XMFLOAT2(m_IsAnimating ? m_GrowthProgress : 1.0f, 1.0f);
    vertex[3].Diffuse = bgColor;
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 前景顶点
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float fgWidth = currentBarWidth * defenseRatio;

	XMFLOAT4 defenseColor{1.0f, 1.0f, 1.0f, 1.0f * m_Alpha };


    float texCoordX = m_IsAnimating ? (defenseRatio * m_GrowthProgress) : defenseRatio;

    vertex[4].Position = XMFLOAT3(x, y, 0.0f);
    vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);
    vertex[4].Diffuse = defenseColor;
    vertex[4].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[5].Position = XMFLOAT3(x + fgWidth, y, 0.0f);
    vertex[5].TexCoord = XMFLOAT2(texCoordX, 0.0f);
    vertex[5].Diffuse = defenseColor;
    vertex[5].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[6].Position = XMFLOAT3(x, y + barHeight, 0.0f);
    vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);
    vertex[6].Diffuse = defenseColor;
    vertex[6].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    vertex[7].Position = XMFLOAT3(x + fgWidth, y + barHeight, 0.0f);
    vertex[7].TexCoord = XMFLOAT2(texCoordX, 1.0f);
    vertex[7].Diffuse = defenseColor;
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
    if (defenseRatio > 0.0f && fgWidth > 0.0f) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_ForegroundTexture);
        Renderer::GetDeviceContext()->Draw(4, 4);
    }

    Renderer::SetDepthEnable(true);
}

void BossDefenceBar::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void BossDefenceBar::SetDefense(int current, int max) {
    m_CurrentDefense = current;
    m_MaxDefense = max;
    if (m_CurrentDefense < 0) m_CurrentDefense = 0;
    if (m_CurrentDefense > m_MaxDefense) m_CurrentDefense = m_MaxDefense;
}

void BossDefenceBar::SetBossName(const std::string& name) {
    m_BossName = name;
}

void BossDefenceBar::Show(float delay) {
    m_IsVisible = true;
    m_GrowthProgress = 0.0f;  // ⬅️ 重置进度
    m_IsAnimating = false;    // ⬅️ 先关闭动画
    m_AnimationDelay = 0.0f;
    m_DelayTimer = 0.0f;

  

    if (delay > 0.0f) {
        m_AnimationDelay = delay;
        m_DelayTimer = 0.0f;
        m_IsAnimating = false;
        printf("[BossDefenceBar] Will grow after %.2fs delay\n", delay);
    }
    else {
        m_AnimationDelay = 0.0f;
        m_IsAnimating = true;
        printf("[BossDefenceBar] Growing now!\n");
    }
}

void BossDefenceBar::Hide() {
    m_IsVisible = false;
    m_IsAnimating = false;
    m_GrowthProgress = 0.0f;
    m_AnimationDelay = 0.0f;
    m_DelayTimer = 0.0f;
}

void BossDefenceBar::ShowInstant() {
    m_IsVisible = true;
    m_IsAnimating = false;
    m_GrowthProgress = 1.0f;
    m_AnimationDelay = 0.0f;
    m_DelayTimer = 0.0f;
}