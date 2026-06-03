#include "Scene\FadeManager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"

void FadeManager::Init() {
    // 创建全屏四边形顶点
    VERTEX_3D vertices[4];

    // 左上角
    vertices[0].Position = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    // 右上角
    vertices[1].Position = XMFLOAT3(SCREEN_WIDTH, 0.0f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    // 左下角
    vertices[2].Position = XMFLOAT3(0.0f, SCREEN_HEIGHT, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    // 右下角
    vertices[3].Position = XMFLOAT3(SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    // 创建顶点缓冲
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 加载着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    // 创建光栅化状态
    D3D11_RASTERIZER_DESC rasterDesc{};
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_NONE;
    rasterDesc.DepthClipEnable = FALSE;
    Renderer::GetDevice()->CreateRasterizerState(&rasterDesc, &m_RasterizerState);

    // 初始化状态
    m_State = FadeState::NONE;
    m_CurrentPhase = FadePhase::NONE;
    m_Alpha = 0.0f;
    m_FadeSpeed = 1.0f;
    m_MiddleDelay = 0.5f;
    m_MiddleTimer = 0.0f;
    m_OnFadeOutComplete = nullptr;
    m_OnFadeComplete = nullptr;


}

void FadeManager::Update() {
    if (m_State == FadeState::NONE) {
        return;
    }

    const float deltaTime = Manager::GetDeltaTime();

    if (deltaTime <= 0.0f || deltaTime > 0.1f) {
        return;
    }

    switch (m_State) {
    case FadeState::FADE_IN:
        m_Alpha -= m_FadeSpeed * deltaTime;
        if (m_Alpha <= 0.0f) {
            m_Alpha = 0.0f;
            m_State = FadeState::NONE;
            printf(" Fade-in complete\n");
            if (m_OnFadeComplete) {
                auto callback = m_OnFadeComplete;
                m_OnFadeComplete = nullptr;
                callback();
            }
        }
        break;

    case FadeState::FADE_OUT:
        m_Alpha += m_FadeSpeed * deltaTime;
        if (m_Alpha >= 1.0f) {
            m_Alpha = 1.0f;
            m_State = FadeState::NONE;
            printf(" Fade-out complete\n");
            if (m_OnFadeOutComplete) {
                auto callback = m_OnFadeOutComplete;
                m_OnFadeOutComplete = nullptr;
                callback();
            }
            if (m_OnFadeComplete) {
                auto callback = m_OnFadeComplete;
                m_OnFadeComplete = nullptr;
                callback();
            }
        }
        break;

    case FadeState::FADE_OUT_IN:
        if (m_CurrentPhase == FadePhase::FADING_OUT) {
            // 阶段1：淡出
            m_Alpha += m_FadeSpeed * deltaTime;
            if (m_Alpha >= 1.0f) {
                m_Alpha = 1.0f;
                m_MiddleTimer = 0.0f;
                m_CurrentPhase = FadePhase::MIDDLE_DELAY;

                if (m_OnFadeOutComplete) {
                    auto callback = m_OnFadeOutComplete;
                    m_OnFadeOutComplete = nullptr;
                    callback();
                }
            }
        }
        else if (m_CurrentPhase == FadePhase::MIDDLE_DELAY) {
            // 阶段2：停留
            m_MiddleTimer += deltaTime;

            if (m_MiddleTimer >= m_MiddleDelay) {
                m_CurrentPhase = FadePhase::FADING_IN;
            }
        }
        else if (m_CurrentPhase == FadePhase::FADING_IN) {
            // 阶段3：淡入
            m_Alpha -= m_FadeSpeed * deltaTime;

            if (m_Alpha <= 0.0f) {
                m_Alpha = 0.0f;
                m_State = FadeState::NONE;
                m_CurrentPhase = FadePhase::NONE;
                printf(" FADE-IN COMPLETE!\n");

                if (m_OnFadeComplete) {
                    auto callback = m_OnFadeComplete;
                    m_OnFadeComplete = nullptr;
                    callback();
                }
            }
        }
        break;
    }
}
void FadeManager::Draw() {
    if (m_Alpha <= 0.01f) {
        return;
    }

    Renderer::SetWorldViewProjection2D();
    Renderer::GetDeviceContext()->RSSetState(m_RasterizerState);
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 纯黑遮罩
    MATERIAL material{};
    material.Diffuse = XMFLOAT4(0.0f, 0.0f, 0.0f, m_Alpha);
    material.TextureEnable = false;
    Renderer::SetMaterial(material);

    Renderer::SetDepthEnable(false);
    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    Renderer::GetDeviceContext()->Draw(4, 0);

    Renderer::SetDepthEnable(true);
}
void FadeManager::Release() {
    if (m_RasterizerState) {
        m_RasterizerState->Release();
        m_RasterizerState = nullptr;
    }
    if (m_InputLayout) {
        m_InputLayout->Release();
        m_InputLayout = nullptr;
    }
    if (m_VertexShader) {
        m_VertexShader->Release();
        m_VertexShader = nullptr;
    }
    if (m_PixelShader) {
        m_PixelShader->Release();
        m_PixelShader = nullptr;
    }
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
}

void FadeManager::StartFadeIn(float speed) {
    m_State = FadeState::FADE_IN;
    m_Alpha = 1.0f;  // 从全黑开始
    m_FadeSpeed = speed;
    m_OnFadeOutComplete = nullptr;
    m_OnFadeComplete = nullptr;
}

void FadeManager::StartFadeOut(float speed, std::function<void()> onComplete) {
    m_State = FadeState::FADE_OUT;
    m_Alpha = 0.0f;  // 从透明开始
    m_FadeSpeed = speed;
    m_OnFadeOutComplete = onComplete;
    m_OnFadeComplete = nullptr;
}

void FadeManager::StartFadeOutIn(float speed, float middleDelay,
    std::function<void()> onMiddle,
    std::function<void()> onComplete) {
    m_State = FadeState::FADE_OUT_IN;
    m_Alpha = 0.0f;
    m_FadeSpeed = speed;
    m_MiddleDelay = middleDelay;
    m_MiddleTimer = 0.0f;
    m_CurrentPhase = FadePhase::FADING_OUT;  
    m_OnFadeOutComplete = onMiddle;
    m_OnFadeComplete = onComplete;

}