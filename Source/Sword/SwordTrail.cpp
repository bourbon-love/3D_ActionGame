#include "SwordTrail.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <algorithm>
#include <cmath>


void SwordTrail::Init() {

    // 初始化参数
    m_TrailLifetime = 0.5f;
    m_TrailWidth = 0.01f;
    m_MinDistance = 0.01f;
    m_MaxTrailPoints = 50;
    m_IsEnabled = true;


    m_LastSwordTipPosition = Vector3(0.0f, 0.0f, 0.0f);

    CreateShaders();

    CreateBlendState();

    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.ByteWidth = sizeof(VERTEX_3D) * m_MaxTrailPoints * 4;
    bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = Renderer::GetDevice()->CreateBuffer(&bufferDesc, nullptr, &m_VertexBuffer);
    if (SUCCEEDED(hr)) {
        printf("           Vertex buffer created\n");
    }
    else {
        printf("          Vertex buffer creation FAILED!\n");
    }

    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.ByteWidth = sizeof(unsigned int) * m_MaxTrailPoints * 6;
    bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = Renderer::GetDevice()->CreateBuffer(&bufferDesc, nullptr, &m_IndexBuffer);
    if (SUCCEEDED(hr)) {
        printf("           Index buffer created\n");
    }
    else {
        printf("          Index buffer creation FAILED!\n");
    }

}
void SwordTrail::Draw() {

    if (!m_IsEnabled) {
        return;
    }

    if (m_TrailPoints.size() < 2) {
        return;
    }

    GenerateTrailMesh();

    if (m_Vertices.empty()) {
        return;
    }


    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    ID3D11Device* device = Renderer::GetDevice();

    // 保存旧的混合状态
    ID3D11BlendState* oldBlendState = nullptr;
    FLOAT oldBlendFactor[4];
    UINT oldSampleMask;
    context->OMGetBlendState(&oldBlendState, oldBlendFactor, &oldSampleMask);

    // 创建Alpha混合状态
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    ID3D11BlendState* blendState = nullptr;
    device->CreateBlendState(&blendDesc, &blendState);
    context->OMSetBlendState(blendState, nullptr, 0xffffffff);

    context->IASetInputLayout(m_InputLayout);
    context->VSSetShader(m_VertexShader, nullptr, 0);
    context->PSSetShader(m_PixelShader, nullptr, 0);


    D3D11_MAPPED_SUBRESOURCE mappedResource;
    HRESULT hr;

    hr = Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
    if (SUCCEEDED(hr)) {
        memcpy(mappedResource.pData, m_Vertices.data(), m_Vertices.size() * sizeof(VERTEX_3D));
        Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
    }

    hr = Renderer::GetDeviceContext()->Map(m_IndexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
    if (SUCCEEDED(hr)) {
        memcpy(mappedResource.pData, m_Indices.data(), m_Indices.size() * sizeof(unsigned int));
        Renderer::GetDeviceContext()->Unmap(m_IndexBuffer, 0);
    }

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetIndexBuffer(m_IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    XMMATRIX identity = XMMatrixIdentity();
    Renderer::SetWorldMatrix(identity);

    MATERIAL material = {};
    material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.Ambient = XMFLOAT4(0.2f, 0.2f, 0.2f, 1.0f);
    material.TextureEnable = false;
    Renderer::SetMaterial(material);

    if (m_Indices.size() > 0) {
        Renderer::GetDeviceContext()->DrawIndexed(static_cast<UINT>(m_Indices.size()), 0, 0);
    }
}

void SwordTrail::Update() {
    if (!m_IsEnabled) return;
    UpdateTrailPoints();
}

void SwordTrail::Release() {
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
    if (m_IndexBuffer) {
        m_IndexBuffer->Release();
        m_IndexBuffer = nullptr;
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
    if (m_BlendState) {
        m_BlendState->Release();
        m_BlendState = nullptr;
    }
}

void SwordTrail::SetTrailProperties(float lifetime, float width, float minDistance) {
    m_TrailLifetime = lifetime;
    m_TrailWidth = width;
    m_MinDistance = minDistance;
}


void SwordTrail::UpdateSwordPosition(const Vector3& swordTipPosition) {

    if (!m_IsEnabled) {
        return;
    }

    Vector3 distance = swordTipPosition - m_LastSwordTipPosition;
    float distanceLength = distance.length();

    const float MAX_NORMAL_DISTANCE = 2.0f;  // 正常移动的最大距离

    if (distanceLength > MAX_NORMAL_DISTANCE) {

        // 清除所有拖尾点
        ClearTrail();

        // 更新最后位置，但不添加点
        m_LastSwordTipPosition = swordTipPosition;
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 正常的距离检测
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (distanceLength >= m_MinDistance) {
        AddTrailPoint(swordTipPosition);
        m_LastSwordTipPosition = swordTipPosition;

    }
}
void SwordTrail::ClearTrail() {
    m_TrailPoints.clear();
    m_Vertices.clear();
    m_Indices.clear();
}

void SwordTrail::AddTrailPoint(const Vector3& position) {

    m_TrailPoints.emplace_back(position, m_TrailLifetime, m_TrailWidth);

    while (m_TrailPoints.size() > static_cast<size_t>(m_MaxTrailPoints)) {
        m_TrailPoints.erase(m_TrailPoints.begin());
    }
}

void SwordTrail::UpdateTrailPoints() {
    float deltaTime = 0.016f; // 60FPS

    auto it = m_TrailPoints.begin();
    while (it != m_TrailPoints.end()) {
        it->lifetime -= deltaTime;
        if (it->lifetime <= 0.0f) {
            it = m_TrailPoints.erase(it);
        }
        else {
            ++it;
        }
    }
}

void SwordTrail::GenerateTrailMesh() {
    m_Vertices.clear();
    m_Indices.clear();

    if (m_TrailPoints.size() < 2) return;

    // 为每个拖尾点生成四边形
    for (size_t i = 0; i < m_TrailPoints.size() - 1; ++i) {
        const TrailPoint& current = m_TrailPoints[i];
        const TrailPoint& next = m_TrailPoints[i + 1];

        // === 添加数据有效性检查 ===
        Vector3 direction = next.position - current.position;
        float directionLength = direction.length();

        // 跳过异常的线段
        if (directionLength > 10.0f || directionLength < 0.001f) {
            continue;
        }

        direction.normalize();

        // 计算当前点的透明度
        float currentAlpha = current.lifetime / current.maxLifetime;
        float nextAlpha = next.lifetime / next.maxLifetime;

        // 平方曲线，让拖尾更自然
        currentAlpha = currentAlpha * currentAlpha;
        nextAlpha = nextAlpha * nextAlpha;

        // 计算垂直向量
        Vector3 up = Vector3(0.0f, 1.0f, 0.0f);
        Vector3 right = Vector3(
            direction.y * up.z - direction.z * up.y,
            direction.z * up.x - direction.x * up.z,
            direction.x * up.y - direction.y * up.x
        );

        if (right.length() > 0.001f) {
            right.normalize();
        }
        else {
            right = Vector3(1.0f, 0.0f, 0.0f); // 默认方向
        }

        // === 限制拖尾宽度 ===
        float maxWidth = 2.0f;
        float currentWidth = std::min(current.width, maxWidth);
        float nextWidth = std::min(next.width, maxWidth);

        // 计算四个顶点位置
        Vector3 currentLeft = current.position - right * (currentWidth * 0.5f);
        Vector3 currentRight = current.position + right * (currentWidth * 0.5f);
        Vector3 nextLeft = next.position - right * (nextWidth * 0.5f);
        Vector3 nextRight = next.position + right * (nextWidth * 0.5f);

        // 拖尾颜色
        XMFLOAT4 currentColor = XMFLOAT4(
            0.4f + 0.4f * currentAlpha,  // R: 0.4-0.8
            0.7f + 0.2f * currentAlpha,  // G: 0.7-0.9
            0.9f + 0.1f * currentAlpha,  // B: 0.9-1.0
            currentAlpha * 0.8f
        );

        XMFLOAT4 nextColor = XMFLOAT4(
            0.9f + 0.1f * currentAlpha,  // R: 0.9-1.0
            0.9f + 0.1f * currentAlpha,  // G: 0.9-1.0
            0.9f + 0.1f * currentAlpha,  // B: 0.9-1.0
            currentAlpha * 0.9f
        );

        // 法向量
        XMFLOAT3 normal = XMFLOAT3(0.0f, 1.0f, 0.0f);

        // 添加四个顶点
        unsigned int baseIndex = static_cast<unsigned int>(m_Vertices.size());

        VERTEX_3D vertex;

        // 左下顶点
        vertex.Position = XMFLOAT3(currentLeft.x, currentLeft.y, currentLeft.z);
        vertex.Normal = normal;
        vertex.Diffuse = currentColor;
        vertex.TexCoord = XMFLOAT2(0.0f, 0.0f);
        m_Vertices.push_back(vertex);

        // 右下顶点
        vertex.Position = XMFLOAT3(currentRight.x, currentRight.y, currentRight.z);
        vertex.Normal = normal;
        vertex.Diffuse = currentColor;
        vertex.TexCoord = XMFLOAT2(1.0f, 0.0f);
        m_Vertices.push_back(vertex);

        // 左上顶点
        vertex.Position = XMFLOAT3(nextLeft.x, nextLeft.y, nextLeft.z);
        vertex.Normal = normal;
        vertex.Diffuse = nextColor;
        vertex.TexCoord = XMFLOAT2(0.0f, 1.0f);
        m_Vertices.push_back(vertex);

        // 右上顶点
        vertex.Position = XMFLOAT3(nextRight.x, nextRight.y, nextRight.z);
        vertex.Normal = normal;
        vertex.Diffuse = nextColor;
        vertex.TexCoord = XMFLOAT2(1.0f, 1.0f);
        m_Vertices.push_back(vertex);

        // 添加索引（两个三角形）
        m_Indices.push_back(baseIndex + 0);
        m_Indices.push_back(baseIndex + 1);
        m_Indices.push_back(baseIndex + 2);

        m_Indices.push_back(baseIndex + 1);
        m_Indices.push_back(baseIndex + 3);
        m_Indices.push_back(baseIndex + 2);
    }
}
void SwordTrail::CreateShaders() {

    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");
}

void SwordTrail::CreateBlendState() {
    m_BlendState = nullptr;
}

Vector3 SwordTrail::CalculateSwordTipPosition(const Vector3& swordPos, const Vector3& swordRotation) {
    float swordLength = 2.0f;

    Vector3 tipDirection = Vector3(
        sinf(swordRotation.y) * cosf(swordRotation.x),
        -sinf(swordRotation.x),
        cosf(swordRotation.y) * cosf(swordRotation.x)
    );

    return swordPos + tipDirection * swordLength;
}