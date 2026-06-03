#include "UI\healthBar.h"
#include "FrameWork\polygon.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\explosion.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"

void HealthBar::Init() {

    m_CurrentHealth = 10;
    m_MaxHealth = 10;

    VERTEX_3D vertices[8];

    vertices[0].Position = XMFLOAT3(-1.0f, 0.1f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(1.0f, 0.1f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-1.0f, -0.1f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(1.0f, -0.1f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    for (int i = 4; i < 8; i++) {
        vertices[i] = vertices[i - 4];
    }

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
}

void HealthBar::Draw() {

    float healthRatio = (m_MaxHealth > 0) ? (float)m_CurrentHealth / (float)m_MaxHealth : 0.0f;

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    vertex[0].Position = XMFLOAT3(-1.0f, 0.1f, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[0].Diffuse = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.8f); 
    vertex[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertex[1].Position = XMFLOAT3(1.0f, 0.1f, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[1].Diffuse = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.8f);
    vertex[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertex[2].Position = XMFLOAT3(-1.0f, -0.1f, 0.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[2].Diffuse = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.8f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertex[3].Position = XMFLOAT3(1.0f, -0.1f, 0.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[3].Diffuse = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.8f);
    vertex[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    float foregroundRight = -1.0f + 2.0f * healthRatio; 

    float red = (healthRatio < 0.5f) ? 1.0f : (1.0f - healthRatio) * 2.0f;
    float green = (healthRatio > 0.5f) ? 1.0f : healthRatio * 2.0f;
    float blue = 0.0f;

    vertex[4].Position = XMFLOAT3(-1.0f, 0.1f, 0.0f);
    vertex[4].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[4].Diffuse = XMFLOAT4(red, green, blue, 1.0f);
    vertex[4].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertex[5].Position = XMFLOAT3(foregroundRight, 0.1f, 0.0f);
    vertex[5].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[5].Diffuse = XMFLOAT4(red, green, blue, 1.0f);
    vertex[5].TexCoord = XMFLOAT2(healthRatio, 0.0f);

    vertex[6].Position = XMFLOAT3(-1.0f, -0.1f, 0.0f);
    vertex[6].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[6].Diffuse = XMFLOAT4(red, green, blue, 1.0f);
    vertex[6].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertex[7].Position = XMFLOAT3(foregroundRight, -0.1f, 0.0f);
    vertex[7].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertex[7].Diffuse = XMFLOAT4(red, green, blue, 1.0f);
    vertex[7].TexCoord = XMFLOAT2(healthRatio, 1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);


    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    if (camera) {
        XMMATRIX view = camera->GetViewMatrix();

        XMMATRIX invView = XMMatrixInverse(nullptr, view);
        invView.r[3].m128_f32[0] = 0.0f;  
        invView.r[3].m128_f32[1] = 0.0f;
        invView.r[3].m128_f32[2] = 0.0f;

        XMMATRIX world, scale, trans;
        scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
        trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
        world = scale * invView * trans;

        Renderer::SetWorldMatrix(world);
    }

    MATERIAL material{};
    material.Diffuse = { 1.0f, 1.0f, 1.0f, 1.0f };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    //Renderer::SetDepthEnable(false);

    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_BackgroundTexture);
    Renderer::GetDeviceContext()->Draw(4, 0);

    if (healthRatio > 0.0f) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_ForegroundTexture);
        Renderer::GetDeviceContext()->Draw(4, 4); 
    }

    //Renderer::SetDepthEnable(true);
}
void HealthBar::Update()
{

   
}

void HealthBar::Release() {


    m_VertexBuffer->Release();
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

void HealthBar::SetHealth(int current, int max)
{
    m_CurrentHealth = current;
    m_MaxHealth = max;

    if (m_CurrentHealth < 0) m_CurrentHealth = 0;
    if (m_CurrentHealth > m_MaxHealth) m_CurrentHealth = m_MaxHealth;
}
