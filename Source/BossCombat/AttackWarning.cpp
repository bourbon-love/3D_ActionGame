// AttackWarning.cpp
#include "AttackWarning.h"
#include "Framework/renderer.h"
#include "Framework/manager.h"

void AttackWarning::Init() {
    m_Timer = 0.0f;
    m_Alpha = 0.0f;
    m_IsFading = false;
    m_PulseSpeed = 2.0f;
    m_Texture = nullptr;
    m_VertexBuffer = nullptr;
    m_MeshGenerated = false;
    // 加载Shader
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

}

void AttackWarning::Update() {
    m_Timer += Manager::GetDeltaTime();

    if (m_IsFading) {
        // 淡出
        m_Alpha -= Manager::GetDeltaTime() * 2.0f;
        if (m_Alpha <= 0.0f) {
            SetDestroy();
        }
    }
    else {
        // 淡入 + 脉动效果
        float fadeInProgress = m_Timer / 0.3f;  // 0.3秒淡入
        float baseFade = fminf(fadeInProgress, 1.0f);

        // 脉动效果：sin波动
        float pulse = 0.2f + 0.3f * (sinf(m_Timer * m_PulseSpeed * XM_2PI) * 0.5f + 0.5f);

        m_Alpha = baseFade * pulse;

        // 时间到了自动淡出
        if (m_Timer >= m_Duration) {
            FadeOut();
        }
    }
}

void AttackWarning::Draw() {
    // 如果网格还没生成，先生成
    if (!m_MeshGenerated) {
        GenerateMesh();
        m_MeshGenerated = true;
    }

    if (!m_VertexBuffer) {
        return;
    }
    if (m_Alpha <= 0.01f) {
        return;
    }

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 保存当前渲染状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    ID3D11BlendState* prevBlendState = nullptr;
    FLOAT prevBlendFactor[4];
    UINT prevSampleMask;
    context->OMGetBlendState(&prevBlendState, prevBlendFactor, &prevSampleMask);

    ID3D11DepthStencilState* prevDepthState = nullptr;
    UINT prevStencilRef;
    context->OMGetDepthStencilState(&prevDepthState, &prevStencilRef);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 设置加法混合（让颜色更亮）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;  // 加法混合
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    ID3D11BlendState* blendState = nullptr;
    Renderer::GetDevice()->CreateBlendState(&blendDesc, &blendState);

    // 关闭深度写入
    D3D11_DEPTH_STENCIL_DESC depthDesc = {};
    depthDesc.DepthEnable = TRUE;
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    depthDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    depthDesc.StencilEnable = FALSE;

    ID3D11DepthStencilState* depthState = nullptr;
    Renderer::GetDevice()->CreateDepthStencilState(&depthDesc, &depthState);

    // 应用状态
    context->OMSetBlendState(blendState, nullptr, 0xffffffff);
    context->OMSetDepthStencilState(depthState, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 渲染设置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    context->IASetInputLayout(m_InputLayout);
    context->VSSetShader(m_VertexShader, nullptr, 0);
    context->PSSetShader(m_PixelShader, nullptr, 0);

    XMMATRIX world = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    Renderer::SetWorldMatrix(world);

    // 材质设置 - 增强亮度
    MATERIAL material{};
    material.Diffuse = XMFLOAT4(1.5f, 1.5f, 1.5f, m_Alpha);  // 1.5倍亮度
    material.Ambient = XMFLOAT4(0.8f, 0.8f, 0.8f, m_Alpha);
    material.Emission = XMFLOAT4(
        m_Color.x * 0.3f,  // 添加自发光
        m_Color.y * 0.3f,
        m_Color.z * 0.3f,
        m_Alpha
    );
    material.TextureEnable = false;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    context->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);

    if (m_Shape == WarningShape::CIRCLE) {
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    }
    else if (m_Shape == WarningShape::CONE) {
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }

    context->Draw(m_VertexCount, 0);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 恢复渲染状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    context->OMSetBlendState(prevBlendState, prevBlendFactor, prevSampleMask);
    context->OMSetDepthStencilState(prevDepthState, prevStencilRef);

    // 释放临时对象
    if (blendState) blendState->Release();
    if (depthState) depthState->Release();
    if (prevBlendState) prevBlendState->Release();
    if (prevDepthState) prevDepthState->Release();
}
void AttackWarning::FadeOut() {
    m_IsFading = true;
}

void AttackWarning::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}