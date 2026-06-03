// TitleBackground.cpp 
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "TitleBackground.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\camera.h"
using namespace std;

void TitleBackground::Init(float worldWidth, float worldHeight, const char* texturePath) {
    m_WorldWidth = worldWidth;
    m_WorldHeight = worldHeight;

    // 创建顶点缓冲（中心对齐的四边形）
    VERTEX_3D vertices[4];

    float halfW = worldWidth * 0.5f;
    float halfH = worldHeight * 0.5f;

    vertices[0].Position = XMFLOAT3(-halfW, halfH, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(halfW, halfH, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-halfW, -halfH, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(halfW, -halfH, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(vertices);
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 加载纹理
    m_Texture = Texture::Load(texturePath);

    // 加载着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "TitleVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "TitlePS.cso");
    //Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "FilterVS.cso");
    //Renderer::CreatePixelShader(&m_PixelShader, "Filter1PS.cso");

    m_Color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

    // 初始化波纹系统
    for (int i = 0; i < MAX_RIPPLES; i++) {
        m_Ripples[i].active = false;
    }
    m_AmbientWaveTime = 0.0f;

    // 创建波纹常量缓冲区
    CreateRippleConstantBuffer();

    printf(" TitleBackground created with ripple effect (%.1fx%.1f)\n", worldWidth, worldHeight);
}

void TitleBackground::CreateRippleConstantBuffer() {
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(RippleConstantBuffer);
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.CPUAccessFlags = 0;

    Renderer::GetDevice()->CreateBuffer(&bd, nullptr, &m_RippleConstantBuffer);
}

void TitleBackground::Update() {
    UpdateRipples(0.016f);
}

void TitleBackground::UpdateRipples(float deltaTime) {
    // 更新背景波动时间
    m_AmbientWaveTime += deltaTime;

    // 更新所有活跃波纹
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (m_Ripples[i].active) {
            m_Ripples[i].time += deltaTime;

            // 检查是否超时
            if (m_Ripples[i].time >= m_Ripples[i].maxTime) {
                m_Ripples[i].active = false;
            }
        }
    }
}

void TitleBackground::UpdateRippleConstantBuffer() {
    RippleConstantBuffer cb;

    // 统计活跃波纹数量
    int activeCount = 0;
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (m_Ripples[i].active) {
            // 填充波纹数据
            cb.rippleData[activeCount].x = m_Ripples[i].center.x;
            cb.rippleData[activeCount].y = m_Ripples[i].center.y;
            cb.rippleData[activeCount].z = m_Ripples[i].time;
            cb.rippleData[activeCount].w = m_Ripples[i].maxTime;

            // 填充波纹参数
            cb.rippleParams[activeCount].x = (float)m_Ripples[i].type;
            cb.rippleParams[activeCount].y = m_Ripples[i].strength;
            cb.rippleParams[activeCount].z = m_Ripples[i].radius;
            cb.rippleParams[activeCount].w = m_Ripples[i].frequency;

            activeCount++;
        }
    }

    // 填充控制参数
    cb.rippleControl.x = (float)activeCount;
    cb.rippleControl.y = m_AmbientWaveTime;
    cb.rippleControl.z = 0.0f;
    cb.rippleControl.w = 0.0f;

    // 更新GPU缓冲区
    Renderer::GetDeviceContext()->UpdateSubresource(m_RippleConstantBuffer, 0, nullptr, &cb, 0, 0);
}

void TitleBackground::Draw() {
    // 设置着色器
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    //  更新并绑定波纹常量缓冲区到b6
    UpdateRippleConstantBuffer();
    Renderer::GetDeviceContext()->PSSetConstantBuffers(6, 1, &m_RippleConstantBuffer);

    // 关闭深度测试（背景永远在最后面）
    Renderer::SetDepthEnable(false);

    // 设置世界矩阵
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;
    Renderer::SetWorldMatrix(world);

    // 设置材质
    MATERIAL material{};
    material.Diffuse = m_Color;
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    // 设置顶点缓冲
    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    // 绘制
    Renderer::GetDeviceContext()->Draw(4, 0);

    // 恢复深度测试
    Renderer::SetDepthEnable(true);
}

void TitleBackground::AddRipple(float worldX, float worldY, RippleType type) {
    // 转换世界坐标到UV坐标
    XMFLOAT2 uv = WorldToUV(worldX, worldY);
    AddRipple(uv, type);
}

void TitleBackground::AddRipple(XMFLOAT2 uvCoord, RippleType type) {
    int slot = FindFreeRippleSlot();
    if (slot == -1) {
        printf(" No free ripple slot!\n");
        return;
    }

    // 根据类型设置参数
    m_Ripples[slot].center = uvCoord;
    m_Ripples[slot].time = 0.0f;
    m_Ripples[slot].type = type;

    switch (type) {
    case RIPPLE_SNOWFLAKE:
        m_Ripples[slot].maxTime = 1.2f;      // 持续时间短
        m_Ripples[slot].strength = 0.003f;   // 强度低
        m_Ripples[slot].radius = 0.08f;      // 半径小
        m_Ripples[slot].frequency = 10.0f;   // 频率高（细密）
        break;

    case RIPPLE_CLICK:
        m_Ripples[slot].maxTime = 2.0f;
        m_Ripples[slot].strength = 0.015f;
        m_Ripples[slot].radius = 0.15f;
        m_Ripples[slot].frequency = 25.0f;
        break;

    case RIPPLE_BUTTON:
        m_Ripples[slot].maxTime = 2.5f;
        m_Ripples[slot].strength = 0.025f;
        m_Ripples[slot].radius = 0.25f;      // 半径大
        m_Ripples[slot].frequency = 18.0f;   // 频率低（宽阔）
        break;
    }

    m_Ripples[slot].active = true;

}

int TitleBackground::FindFreeRippleSlot() {
    // 优先找完全空闲的槽位
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (!m_Ripples[i].active) {
            return i;
        }
    }

    // 如果没有空闲槽位，覆盖最旧的（时间最长的）
    int oldestIndex = 0;
    float maxTime = m_Ripples[0].time;
    for (int i = 1; i < MAX_RIPPLES; i++) {
        if (m_Ripples[i].time > maxTime) {
            maxTime = m_Ripples[i].time;
            oldestIndex = i;
        }
    }

    return oldestIndex;
}

XMFLOAT2 TitleBackground::WorldToUV(float worldX, float worldY) {
    // 世界坐标系：X(-10到10), Y(-7.5到7.5)
    // UV坐标系：X(0到1), Y(0到1)

    float uvX = (worldX + m_WorldWidth * 0.5f) / m_WorldWidth;
    float uvY = (-worldY + m_WorldHeight * 0.5f) / m_WorldHeight;  // Y轴翻转

    // 限制在0-1范围
    uvX = max(0.0f, min(1.0f, uvX));
    uvY = max(0.0f, min(1.0f, uvY));

    return XMFLOAT2(uvX, uvY);
}

void TitleBackground::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
    if (m_RippleConstantBuffer) m_RippleConstantBuffer->Release();
}