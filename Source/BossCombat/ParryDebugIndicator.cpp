// ParryDebugIndicator.cpp
#include "ParryDebugIndicator.h"
#include "Framework/renderer.h"
#include "Framework/manager.h"
#include <FrameWork/Camera.h>

void ParryDebugIndicator::Init() {
    m_Timer = 0.0f;
    m_BounceHeight = 0.0f;
    m_Alpha = 0.0f;
    m_IsActive = false;

    // 加载Shader
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    // 创建Billboard顶点
    VERTEX_3D vertex[4];
    float size = 0.4f;  // 感叹号大小

    vertex[0].Position = XMFLOAT3(-size, -size, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[0].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertex[1].Position = XMFLOAT3(size, -size, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[1].TexCoord = XMFLOAT2(1.0f, 1.0f);

    vertex[2].Position = XMFLOAT3(-size, size, 0.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[2].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertex[3].Position = XMFLOAT3(size, size, 0.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertex[3].TexCoord = XMFLOAT2(1.0f, 0.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = vertex;

    Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer);

    // 加载感叹号纹理 (如果没有纹理就用纯色)
    // Renderer::CreateTextureFromFile("asset/texture/exclamation.png", &m_Texture);
    m_Texture = nullptr;  // 暂时用纯色
}

void ParryDebugIndicator::Update() {
    if (!m_IsActive) return;

    m_Timer += Manager::GetDeltaTime();

    // 上下浮动效果
    m_BounceHeight = sinf(m_Timer * 5.0f) * 0.3f;

    // 脉动透明度
    m_Alpha = 0.7f + 0.3f * sinf(m_Timer * 8.0f);
}

void ParryDebugIndicator::Draw() {
    if (!m_IsActive || m_Alpha <= 0.0f) return;

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();

    // 保存渲染状态
    ID3D11BlendState* prevBlendState = nullptr;
    FLOAT prevBlendFactor[4];
    UINT prevSampleMask;
    context->OMGetBlendState(&prevBlendState, prevBlendFactor, &prevSampleMask);

    // 设置Alpha混合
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
    Renderer::GetDevice()->CreateBlendState(&blendDesc, &blendState);
    context->OMSetBlendState(blendState, nullptr, 0xffffffff);

    // 关闭深度写入
    Renderer::SetDepthEnable(false);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 简化的Billboard变换
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    if (!camera) return;

    XMMATRIX view = camera->GetViewMatrix();

    // 提取相机的右向量和上向量
    XMFLOAT3 right = XMFLOAT3(
        XMVectorGetX(view.r[0]),
        XMVectorGetX(view.r[1]),
        XMVectorGetX(view.r[2])
    );

    XMFLOAT3 up = XMFLOAT3(
        XMVectorGetY(view.r[0]),
        XMVectorGetY(view.r[1]),
        XMVectorGetY(view.r[2])
    );

    // 计算前向量
    XMFLOAT3 forward;
    forward.x = up.y * right.z - up.z * right.y;
    forward.y = up.z * right.x - up.x * right.z;
    forward.z = up.x * right.y - up.y * right.x;

    //  构建Billboard矩阵
    XMMATRIX billboardRot = XMMatrixIdentity();
    billboardRot.r[0] = XMVectorSet(right.x, right.y, right.z, 0.0f);
    billboardRot.r[1] = XMVectorSet(up.x, up.y, up.z, 0.0f);
    billboardRot.r[2] = XMVectorSet(forward.x, forward.y, forward.z, 0.0f);
    billboardRot.r[3] = XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);

    // 添加浮动效果
    Vector3 pos = m_Position;
    pos.y += m_BounceHeight;

    XMMATRIX trans = XMMatrixTranslation(pos.x, pos.y, pos.z);
    XMMATRIX world = billboardRot * trans;

    Renderer::SetWorldMatrix(world);

    // 设置材质 - 红色感叹号
    MATERIAL material{};
    material.Diffuse = XMFLOAT4(1.0f, 0.0f, 0.0f, m_Alpha);
    material.Ambient = XMFLOAT4(1.0f, 0.0f, 0.0f, m_Alpha);
    material.Emission = XMFLOAT4(0.8f, 0.0f, 0.0f, m_Alpha);
    material.TextureEnable = false;  

    Renderer::SetMaterial(material);

    // 设置Shader
    context->IASetInputLayout(m_InputLayout);
    context->VSSetShader(m_VertexShader, nullptr, 0);
    context->PSSetShader(m_PixelShader, nullptr, 0);

    // 绘制
    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    context->Draw(4, 0);

    // 恢复状态
    Renderer::SetDepthEnable(true);
    context->OMSetBlendState(prevBlendState, prevBlendFactor, prevSampleMask);
    if (blendState) blendState->Release();
    if (prevBlendState) prevBlendState->Release();
}


void ParryDebugIndicator::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
    if (m_Texture) m_Texture->Release();
}