#include "Scene\SplashScene.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"
#include "Scene\title.h"

SplashScene::SplashScene(const char* texturePath, float duration) {
    m_Duration = duration;
    m_Texture = Texture::Load(texturePath);
}

void SplashScene::Init() {
    VERTEX_3D vertices[4];
    vertices[0].Position = XMFLOAT3(0.0f, 0.0f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(SCREEN_WIDTH, 0.0f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(0.0f, SCREEN_HEIGHT, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    m_Timer = 0.0f;
    m_Alpha = 0.0f;
    m_FadingIn = true;
    m_FadingOut = false;
    m_Completed = false;  

    printf(" SplashScene initialized (%.1fs duration)\n", m_Duration);
}

void SplashScene::Uninit() {
    if (m_InputLayout) { m_InputLayout->Release(); m_InputLayout = nullptr; }
    if (m_VertexShader) { m_VertexShader->Release(); m_VertexShader = nullptr; }
    if (m_PixelShader) { m_PixelShader->Release(); m_PixelShader = nullptr; }
    if (m_VertexBuffer) { m_VertexBuffer->Release(); m_VertexBuffer = nullptr; }
    if (m_Texture) { m_Texture->Release(); m_Texture = nullptr; }

    printf(" SplashScene cleaned up\n");
}

void SplashScene::Update() {
    if (m_Completed) {
        return;  
    }

    float deltaTime = Manager::GetDeltaTime();
    m_Timer += deltaTime;

    if (m_FadingIn) {
        m_Alpha += deltaTime * 1.0f;
        if (m_Alpha >= 1.0f) {
            m_Alpha = 1.0f;
            m_FadingIn = false;
            printf(" Splash fade-in complete\n");
        }
    }
    else if (!m_FadingOut && m_Timer >= m_Duration + 1.0f) {
        m_FadingOut = true;
        printf(" Splash starting fade-out\n");
    }
    else if (m_FadingOut) {
        m_Alpha -= deltaTime * 1.0f;
        if (m_Alpha <= 0.0f) {
            m_Alpha = 0.0f;
            m_Completed = true;  

            printf(" Splash complete, switching to Title\n");
            Manager::SetScene<Title>();
        }
    }
}

void SplashScene::Draw() {
    Renderer::SetWorldViewProjection2D();
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Renderer::SetDepthEnable(false);
    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // 先绘制黑色背景
    MATERIAL blackMaterial{};
    blackMaterial.Diffuse = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f - m_Alpha);
    blackMaterial.TextureEnable = false;
    Renderer::SetMaterial(blackMaterial);
    Renderer::GetDeviceContext()->Draw(4, 0);

    // 再绘制纹理
    if (m_Alpha > 0.01f) {
        MATERIAL material{};
        material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, m_Alpha);
        material.TextureEnable = true;
        Renderer::SetMaterial(material);
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
        Renderer::GetDeviceContext()->Draw(4, 0);
    }

    Renderer::SetDepthEnable(true);
}