// ========== ElementIcon.cpp ==========
#include "ElementIcon.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"

void ElementIcon::Init() {
    m_Type = ElementType::METAL;
    m_ScreenX = 0.0f;
    m_ScreenY = 0.0f;
    m_Size = 60.0f;  // 默认60像素
    m_Active = false;
    m_Visible = true;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 创建动态顶点缓冲
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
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

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 加载五行纹理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Texture = Texture::Load("asset\\texture\\wuxing.png");

    if (!m_Texture) {
        printf(" ElementIcon texture failed to load!\n");
    }

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    printf(" ElementIcon initialized\n");
}

void ElementIcon::Draw() {
    if (!m_Visible) return;

    // 更新顶点数据
    UpdateVertices();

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

void ElementIcon::UpdateVertices() {
    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // UV 坐标计算（错位布局）
    // 第一行：[金(0.0)] [木(0.333)] [水(0.667)]
    // 第二行：[0.167空] [火(0.333)] [土(0.5)]
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float uvX = 0.0f;
    float uvY = 0.0f;

    switch (m_Type) {
    case ElementType::METAL:  // 金 - 第一行左
        uvX = 0.0f * UV_WIDTH;
        uvY = 0.0f * UV_HEIGHT;
        break;

    case ElementType::WOOD:   // 木 - 第一行中
        uvX = 1.0f * UV_WIDTH;
        uvY = 0.0f * UV_HEIGHT;
        break;

    case ElementType::WATER:  // 水 - 第一行右
        uvX = 2.0f * UV_WIDTH;
        uvY = 0.0f * UV_HEIGHT;
        break;

    case ElementType::FIRE:   // 火 - 第二行左（偏移）
        uvX = UV_OFFSET_X + 0.0f * UV_WIDTH;  //  加上偏移
        uvY = 1.0f * UV_HEIGHT;
        break;

    case ElementType::EARTH:  // 土 - 第二行中（偏移）
        uvX = UV_OFFSET_X + 1.0f * UV_WIDTH;  //  加上偏移
        uvY = 1.0f * UV_HEIGHT;
        break;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 屏幕位置和大小
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float x = m_ScreenX;
    float y = m_ScreenY;
    float size = m_Size;

    // 设置颜色
    XMFLOAT4 color;
    if (m_Active) {
        color = XMFLOAT4(1.5f, 1.5f, 1.5f, 1.0f);
    }
    else {
        float brightness = 0.4f + (size / 70.0f) * 0.4f;
        float alpha = 0.6f + (size / 70.0f) * 0.3f;
        color = XMFLOAT4(brightness, brightness, brightness, alpha);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 设置顶点
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 左上角
    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].TexCoord = XMFLOAT2(uvX, uvY);
    vertex[0].Diffuse = color;
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右上角
    vertex[1].Position = XMFLOAT3(x + size, y, 0.0f);
    vertex[1].TexCoord = XMFLOAT2(uvX + UV_WIDTH, uvY);
    vertex[1].Diffuse = color;
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 左下角
    vertex[2].Position = XMFLOAT3(x, y + size, 0.0f);
    vertex[2].TexCoord = XMFLOAT2(uvX, uvY + UV_HEIGHT);
    vertex[2].Diffuse = color;
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右下角
    vertex[3].Position = XMFLOAT3(x + size, y + size, 0.0f);
    vertex[3].TexCoord = XMFLOAT2(uvX + UV_WIDTH, uvY + UV_HEIGHT);
    vertex[3].Diffuse = color;
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
}
void ElementIcon::Update() {
    // 可以添加呼吸灯动画
}

void ElementIcon::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void ElementIcon::SetElementType(ElementType type) {
    m_Type = type;
}

void ElementIcon::SetScreenPosition(float x, float y) {
    m_ScreenX = x;
    m_ScreenY = y;
}

void ElementIcon::SetSize(float size) {
    m_Size = size;
}

void ElementIcon::SetActive(bool active) {
    m_Active = active;
}