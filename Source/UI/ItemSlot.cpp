// ========== ItemSlot.cpp ==========
#include "ItemSlot.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\texture.h"

void ItemSlot::Init() {
    m_Color = ItemColor::RED;
    m_ScreenX = 0.0f;
    m_ScreenY = 0.0f;
    m_Size = 80.0f;  
    m_Count = 0;
    m_Selected = false;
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
    // 加载纹理（2x2布局）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Texture = Texture::Load("asset\\texture\\hulu1.png");

    if (!m_Texture) {
        printf(" ItemSlot texture failed to load!\n");
    }

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    printf(" ItemSlot initialized\n");
}

void ItemSlot::Draw() {
    if (!m_Visible) return;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新顶点数据
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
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

void ItemSlot::UpdateVertices() {
    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 计算UV坐标（根据葫芦颜色）
    // 纹理布局：[红色][蓝色]
    //           [绿色][黄色]
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float uvX = 0.0f;
    float uvY = 0.0f;

    switch (m_Color) {
    case ItemColor::RED:    uvX = 0.0f;    uvY = 0.0f;    break;  // 左上
    case ItemColor::BLUE:   uvX = 0.5f;    uvY = 0.0f;    break;  // 右上
    case ItemColor::GREEN:  uvX = 0.0f;    uvY = 0.5f;    break;  // 左下
    case ItemColor::YELLOW: uvX = 0.5f;    uvY = 0.5f;    break;  // 右下
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 计算屏幕位置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float x = m_ScreenX;
    float y = m_ScreenY;
    float size = m_Size;

    if (m_Selected) {
        float scale = 1.1f;
        size *= scale;
        x -= (size - m_Size) / 2.0f;  // 居中放大
        y -= (size - m_Size) / 2.0f;
    }

    //  选中状态：高亮
    float alpha = m_Selected ? 1.0f : 1.0f;
    XMFLOAT4 color(1.0f, 1.0f, 1.0f, alpha);

    // 左上角
    vertex[0].Position = XMFLOAT3(x, y, 0.0f);
    vertex[0].TexCoord = XMFLOAT2(uvX, uvY);
    vertex[0].Diffuse = color;
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右上角
    vertex[1].Position = XMFLOAT3(x + size, y, 0.0f);
    vertex[1].TexCoord = XMFLOAT2(uvX + UV_SIZE, uvY);
    vertex[1].Diffuse = color;
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 左下角
    vertex[2].Position = XMFLOAT3(x, y + size, 0.0f);
    vertex[2].TexCoord = XMFLOAT2(uvX, uvY + UV_SIZE);
    vertex[2].Diffuse = color;
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    // 右下角
    vertex[3].Position = XMFLOAT3(x + size, y + size, 0.0f);
    vertex[3].TexCoord = XMFLOAT2(uvX + UV_SIZE, uvY + UV_SIZE);
    vertex[3].Diffuse = color;
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
}

void ItemSlot::Update() {
    // 可以添加动画效果
}

void ItemSlot::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}

void ItemSlot::SetItemColor(ItemColor color) {
    m_Color = color;
}

void ItemSlot::SetScreenPosition(float x, float y) {
    m_ScreenX = x;
    m_ScreenY = y;
}

void ItemSlot::SetSize(float size) {
    m_Size = size;
}

void ItemSlot::SetCount(int count) {
    m_Count = count;
}

void ItemSlot::SetSelected(bool selected) {
    m_Selected = selected;
}