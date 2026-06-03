// CircleWarning.cpp
#include "CircleWarning.h"
#include "Framework/renderer.h"

void CircleWarning::Init()
{
    m_Shape = WarningShape::CIRCLE;
    m_Radius = 5.0f;
    m_InnerRadius = 1.0f;
    m_Segments = 64;

    // 调用父类Init
    AttackWarning::Init();
}

void CircleWarning::GenerateMesh() {
    m_Vertices.clear();
    m_Segments = 64;  // 64个分段，足够圆滑

    float angleStep = XM_2PI / m_Segments;

    // 生成圆环网格（Triangle Strip）
    for (int i = 0; i <= m_Segments; i++) {
        float angle = i * angleStep;
        float cosA = cosf(angle);
        float sinA = sinf(angle);

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 外圈顶点
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        VERTEX_3D outerVert;
        outerVert.Position = XMFLOAT3(
            cosA * m_Radius,
            0.1f,  // 略微抬高，避免Z-fighting
            sinA * m_Radius
        );
        outerVert.Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        outerVert.Diffuse = XMFLOAT4(m_Color.x, m_Color.y, m_Color.z, 0.8f);  // 外圈较亮
        outerVert.TexCoord = XMFLOAT2(1.0f, (float)i / m_Segments);

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 内圈顶点（可选，制造空心效果）
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        VERTEX_3D innerVert;
        innerVert.Position = XMFLOAT3(
            cosA * m_InnerRadius,
            0.1f,
            sinA * m_InnerRadius
        );
        innerVert.Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        innerVert.Diffuse = XMFLOAT4(m_Color.x, m_Color.y, m_Color.z, 0.2f);  // 内圈较暗
        innerVert.TexCoord = XMFLOAT2(0.0f, (float)i / m_Segments);

        m_Vertices.push_back(outerVert);
        m_Vertices.push_back(innerVert);
    }

    m_VertexCount = m_Vertices.size();

    // 更新顶点缓冲
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
    }

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * m_VertexCount;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = m_Vertices.data();

    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);
}

void CircleWarning::SetRadius(float radius) {
    m_Radius = radius;
    if (m_MeshGenerated) {
        GenerateMesh();
    }
}

void CircleWarning::SetInnerRadius(float innerRadius) {
    m_InnerRadius = innerRadius;
    if (m_MeshGenerated) {
        GenerateMesh();
    }
}