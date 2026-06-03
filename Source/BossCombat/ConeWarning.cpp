// ConeWarning.cpp
#include "ConeWarning.h"
#include "Framework/renderer.h"


void ConeWarning::Init()
{
    m_Shape = WarningShape::CONE;
    m_Range = 5.0f;
    m_Angle = 90.0f;
    m_Direction = 0.0f;
    m_Segments = 32;

    // 调用父类Init
    AttackWarning::Init();


}

void ConeWarning::GenerateMesh() {
    m_Vertices.clear();
    m_Segments = 32;

    float halfAngle = XMConvertToRadians(m_Angle / 2.0f);
    float directionRad = XMConvertToRadians(m_Direction);
    float angleStep = (m_Angle / m_Segments) * (XM_PI / 180.0f);

    Vector3 center(0.0f, 0.1f, 0.0f);



    for (int i = 0; i < m_Segments; i++) {
        float angle1 = directionRad - halfAngle + (i * angleStep);
        float angle2 = directionRad - halfAngle + ((i + 1) * angleStep);

        // 三角形顶点1：中心点
        VERTEX_3D v1;
        v1.Position = XMFLOAT3(center.x, center.y, center.z);
        v1.Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        v1.Diffuse = XMFLOAT4(m_Color.x, m_Color.y, m_Color.z, 0.6f);
        v1.TexCoord = XMFLOAT2(0.5f, 0.5f);

        // 三角形顶点2：边缘点1
        VERTEX_3D v2;
        v2.Position = XMFLOAT3(
            sinf(angle1) * m_Range,
            0.1f,
            cosf(angle1) * m_Range
        );
        v2.Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        v2.Diffuse = XMFLOAT4(m_Color.x, m_Color.y, m_Color.z, 1.0f);
        v2.TexCoord = XMFLOAT2(0.5f + 0.5f * sinf(angle1), 0.5f + 0.5f * cosf(angle1));

        // 三角形顶点3：边缘点2
        VERTEX_3D v3;
        v3.Position = XMFLOAT3(
            sinf(angle2) * m_Range,
            0.1f,
            cosf(angle2) * m_Range
        );
        v3.Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
        v3.Diffuse = XMFLOAT4(m_Color.x, m_Color.y, m_Color.z, 1.0f);
        v3.TexCoord = XMFLOAT2(0.5f + 0.5f * sinf(angle2), 0.5f + 0.5f * cosf(angle2));

        m_Vertices.push_back(v1);
        m_Vertices.push_back(v2);
        m_Vertices.push_back(v3);
    }

    m_VertexCount = m_Vertices.size();



    // 更新顶点缓冲
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * m_VertexCount;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = m_Vertices.data();

    HRESULT hr = Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);
    if (FAILED(hr)) {
        printf("[ConeWarning] ERROR: Failed to create vertex buffer! HRESULT: 0x%08X\n", hr);
    }
    
}

void ConeWarning::SetRange(float range) {
    m_Range = range;
    if (m_MeshGenerated) {
        GenerateMesh();
    }
}

void ConeWarning::SetAngle(float angle) {
    m_Angle = angle;
    if (m_MeshGenerated) {
        GenerateMesh();
    }
}

void ConeWarning::SetDirection(float direction) {
    m_Direction = direction;
    if (m_MeshGenerated) {
        GenerateMesh();
    }
}
