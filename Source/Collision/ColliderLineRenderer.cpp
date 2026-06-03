// ========== SimpleLineRenderer.cpp ==========

#include "ColliderLineRenderer.h"
#include "FrameWork\renderer.h"
#include "FrameWork\camera.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"

void SimpleLineRenderer::Init() {
    // 创建动态顶点缓冲区
    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(LineVertex) * MAX_LINES * 2; // 每条线2个顶点
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    Renderer::GetDevice()->CreateBuffer(&bd, nullptr, &m_VertexBuffer);

    // 加载简单的线条着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");
}

void SimpleLineRenderer::Update() {
    Clear();
}

void SimpleLineRenderer::Draw() {
    if (m_Lines.empty()) return;

    // 更新顶点缓冲区
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    HRESULT hr = Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
    if (SUCCEEDED(hr)) {
        memcpy(mappedResource.pData, m_Lines.data(), sizeof(LineVertex) * m_Lines.size());
        Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
    }

    // 设置渲染状态
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

    UINT stride = sizeof(LineVertex);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);

    // 设置世界矩阵为单位矩阵
    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    MATERIAL material = {};
    material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.Ambient = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.TextureEnable = false;  
    Renderer::SetMaterial(material);

    // 绘制所有线条
    Renderer::GetDeviceContext()->Draw(static_cast<UINT>(m_Lines.size()), 0);
}

void SimpleLineRenderer::AddLine(Vector3 start, Vector3 end, XMFLOAT4 color) {
    if (m_Lines.size() >= MAX_LINES * 2) return; // 防止溢出

    LineVertex v1, v2;
    v1.position = XMFLOAT3(start.x, start.y, start.z);
    v1.normal = XMFLOAT3(0.0f, 1.0f, 0.0f);     
    v1.color = color;
    v1.texcoord = XMFLOAT2(0.0f, 0.0f);          

    v2.position = XMFLOAT3(end.x, end.y, end.z);
    v2.normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    v2.color = color;
    v2.texcoord = XMFLOAT2(1.0f, 1.0f);

    m_Lines.push_back(v1);
    m_Lines.push_back(v2);
}

void SimpleLineRenderer::AddBox(Vector3 center, Vector3 size, XMFLOAT4 color) {
    Vector3 halfSize = size * 0.5f;

    // 定义盒子的8个顶点
    Vector3 corners[8] = {
        center + Vector3(-halfSize.x, -halfSize.y, -halfSize.z), // 0
        center + Vector3(+halfSize.x, -halfSize.y, -halfSize.z), // 1
        center + Vector3(+halfSize.x, +halfSize.y, -halfSize.z), // 2
        center + Vector3(-halfSize.x, +halfSize.y, -halfSize.z), // 3
        center + Vector3(-halfSize.x, -halfSize.y, +halfSize.z), // 4
        center + Vector3(+halfSize.x, -halfSize.y, +halfSize.z), // 5
        center + Vector3(+halfSize.x, +halfSize.y, +halfSize.z), // 6
        center + Vector3(-halfSize.x, +halfSize.y, +halfSize.z)  // 7
    };

    // 绘制12条边
    int edges[12][2] = {
        {0,1}, {1,2}, {2,3}, {3,0}, // 后面
        {4,5}, {5,6}, {6,7}, {7,4}, // 前面
        {0,4}, {1,5}, {2,6}, {3,7}  // 连接前后
    };

    for (int i = 0; i < 12; i++) {
        AddLine(corners[edges[i][0]], corners[edges[i][1]], color);
    }
}

void SimpleLineRenderer::AddSphere(Vector3 center, float radius, XMFLOAT4 color, int segments) {
    // 绘制三个圆环
    for (int ring = 0; ring < 3; ring++) {
        for (int i = 0; i < segments; i++) {
            float angle1 = (float)i / segments * XM_2PI;
            float angle2 = (float)(i + 1) / segments * XM_2PI;

            Vector3 p1, p2;

            if (ring == 0) { // XZ平面（水平）
                p1 = center + Vector3(cosf(angle1) * radius, 0, sinf(angle1) * radius);
                p2 = center + Vector3(cosf(angle2) * radius, 0, sinf(angle2) * radius);
            }
            else if (ring == 1) { // XY平面（垂直1）
                p1 = center + Vector3(cosf(angle1) * radius, sinf(angle1) * radius, 0);
                p2 = center + Vector3(cosf(angle2) * radius, sinf(angle2) * radius, 0);
            }
            else { // YZ平面（垂直2）
                p1 = center + Vector3(0, cosf(angle1) * radius, sinf(angle1) * radius);
                p2 = center + Vector3(0, cosf(angle2) * radius, sinf(angle2) * radius);
            }

            AddLine(p1, p2, color);
        }
    }
}

void SimpleLineRenderer::AddArc(Vector3 center, Vector3 direction, float radius, float angle, XMFLOAT4 color) {
    // 计算扇形的基础角度
    float baseAngle = atan2f(direction.x, direction.z);
    float startAngle = baseAngle - angle * 0.5f;
    float endAngle = baseAngle + angle * 0.5f;

    const int segments = 12;

    // 绘制弧边
    for (int i = 0; i < segments; i++) {
        float t1 = (float)i / segments;
        float t2 = (float)(i + 1) / segments;
        float currentAngle1 = startAngle + (endAngle - startAngle) * t1;
        float currentAngle2 = startAngle + (endAngle - startAngle) * t2;

        Vector3 p1 = center + Vector3(sinf(currentAngle1) * radius, 0, cosf(currentAngle1) * radius);
        Vector3 p2 = center + Vector3(sinf(currentAngle2) * radius, 0, cosf(currentAngle2) * radius);

        AddLine(p1, p2, color);
    }

    // 绘制两条边界线
    Vector3 leftBorder = center + Vector3(sinf(startAngle) * radius, 0, cosf(startAngle) * radius);
    Vector3 rightBorder = center + Vector3(sinf(endAngle) * radius, 0, cosf(endAngle) * radius);

    AddLine(center, leftBorder, color);
    AddLine(center, rightBorder, color);
}

void SimpleLineRenderer::Clear() {
    m_Lines.clear();
}

void SimpleLineRenderer::Release() {
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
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
}
