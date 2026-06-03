// swordCursor.cpp
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Sword\SwordCursor.h"
#include "FrameWork\texture.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\input.h"
#include "FrameWork\particle.h"
using namespace std;

void SwordCursor::Init() {
    // 创建四边形顶点
    VERTEX_3D vertices[4];

    // 左上角
    vertices[0].Position = XMFLOAT3(-0.5f, 0.5f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 1.0f); 

    // 右上角
    vertices[1].Position = XMFLOAT3(0.5f, 0.5f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 1.0f); 

    // 左下角
    vertices[2].Position = XMFLOAT3(-0.5f, -0.5f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 0.0f); 

    // 右下角
    vertices[3].Position = XMFLOAT3(0.5f, -0.5f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 0.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 加载纹理
    m_Texture = Texture::Load("asset\\texture\\Title_sword.png");

    // 加载着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    // 创建光栅化状态
    D3D11_RASTERIZER_DESC rasterDesc{};
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_NONE;
    rasterDesc.DepthClipEnable = FALSE;
    rasterDesc.MultisampleEnable = FALSE;

    Renderer::GetDevice()->CreateRasterizerState(&rasterDesc, &m_RasterizerState);

    // 初始化位置
    m_TargetPosition = Vector3(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f);
    m_CurrentPosition = m_TargetPosition;
    m_Scale = Vector3(50.0f, 50.0f, 1.0f);

    m_TiltAngle = 0.0f;
    m_IdleAngle = 0.0f;
    m_TargetTiltAngle = 0.0f;
    m_GlowIntensity = 1.0f;
    m_IsHovering = false;
    m_TrailCounter = 0;
    m_AllowAutoFly = false;
    m_State = State::IDLE;
    m_StateTimer = 0.0f;
    m_IdleTimer = 0.0f;
    m_SnowParticle = nullptr;

    // 飞行系统
    m_FlyStartPos = m_CurrentPosition;
    m_FlyEndPos = m_CurrentPosition;
    m_FlyProgress = 0.0f;
    m_FlyDuration = 2.0f;
    m_FlightCount = 0;

    // 舞剑系统
    m_CurrentDance = DanceAction::HORIZONTAL_SLASH;
    m_DanceProgress = 0.0f;
    m_DanceCenter = Vector3(SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f, 0.0f);
    m_DanceRadius = 150.0f;
    m_DanceActionIndex = 0;

    m_ShakeCount = 0;
    m_MaxShakes = 3;            // 抖动3次
    m_ShakeTimer = 0.0f;
    m_ShakeIntensity = 15.0f;   // 抖动幅度（像素）
    m_ShakeCenter = Vector3(0, 0, 0);

    m_FallStartPos = Vector3(0, 0, 0);
    m_FallEndPos = Vector3(0, 0, 0);
    m_FallProgress = 0.0f;

    m_ThrustProgress = 0.0f;
    m_ThrustSpeed = 2.0f;           // （每秒2次）
    m_ThrustBasePos = Vector3(0, 0, 0);

    m_RestPosition = Vector3(SCREEN_WIDTH - 100.0f, SCREEN_HEIGHT - 100.0f, 0.0f);
    m_RestTimer = 0.0f;

}

void SwordCursor::Update() {
    m_StateTimer += 0.016f;

    POINT mousePos = Input::GetMousePosition();
    Vector3 currentMousePos = Vector3((float)mousePos.x, (float)mousePos.y, 0.0f);
    float mouseMoveDelta = (currentMousePos - m_LastMousePosition).length();

    if (mouseMoveDelta > 1.0f &&
        m_State != State::RESTING &&
        m_State != State::WAKING_UP &&
        m_State != State::HOVERING) { 

        if (m_State != State::IDLE) {
            m_State = State::IDLE;
            m_IdleTimer = 0.0f;
        }
        m_TargetPosition = currentMousePos;
    }

    m_LastMousePosition = currentMousePos;

    switch (m_State) {
    case State::IDLE:
        UpdateIdle();
        break;
    case State::FLYING:
        UpdateFlying();
        break;
    case State::SWORD_DANCE:
        UpdateSwordDance();
        break;
    case State::EXHAUSTED:      
        UpdateExhausted();
        break;
    case State::FALLING:        
        UpdateFalling();
        break;
    case State::RESTING:
        UpdateResting();
        break;
    case State::WAKING_UP:      
        UpdateWakingUp();
        break;
    case State::HOVERING:       
        UpdateHovering();
        break;
    }

    Vector3 oldPosition = m_CurrentPosition;
    // 平滑跟随目标

    float smoothSpeed = (m_State == State::FLYING) ? 0.15f : 0.3f;
    m_CurrentPosition.x += (m_TargetPosition.x - m_CurrentPosition.x) * smoothSpeed;
    m_CurrentPosition.y += (m_TargetPosition.y - m_CurrentPosition.y) * smoothSpeed;
    m_CurrentPosition.z = 0.0f;

    UpdateSnowRepulsion();

    Vector3 moveDirection = m_CurrentPosition - oldPosition;
    float moveDistance = moveDirection.length();

    if (m_State == State::IDLE || m_State == State::HOVERING) {
        m_TargetTiltAngle = m_IdleAngle;
    }
    else
    if (moveDistance > 0.5f &&
        m_State != State::RESTING &&
        m_State != State::EXHAUSTED &&
        m_State != State::WAKING_UP) {  
        // 计算移动方向的角度
        float moveAngle = atan2f(moveDirection.y, moveDirection.x);

        const float textureBaseAngle = (-XM_PI * 3.0f / 4.0f) - (XM_PI / 2.0f);

        // 目标角度 = 移动角度 - 纹理基础角度
        m_TargetTiltAngle = moveAngle - textureBaseAngle;
    }
    else if (m_State == State::RESTING) {
        m_TargetTiltAngle = XM_PIDIV2 - (-XM_PI * 3.0f / 4.0f);
    }


    // 平滑倾斜
    float tiltSpeed = 0.15f;
    m_TiltAngle += (m_TargetTiltAngle - m_TiltAngle) * tiltSpeed;

    // 光效
    if (m_State == State::HOVERING) {
        static float hoverGlow = 0.0f;
        hoverGlow += 0.12f;
        m_GlowIntensity = 1.1f + sinf(hoverGlow) * 0.4f;
    }
    else
    if (m_IsHovering) {
        static float glowTime = 0.0f;
        glowTime += 0.1f;
        m_GlowIntensity = 1.0f + sinf(glowTime) * 0.3f;
    }
    else if (m_State == State::FLYING) {
        static float flyGlow = 0.0f;
        flyGlow += 0.08f;
        m_GlowIntensity = 1.0f + sinf(flyGlow) * 0.2f;
    }
    else if (m_State == State::SWORD_DANCE) {
        static float danceGlow = 0.0f;
        danceGlow += 0.15f;
        m_GlowIntensity = 1.2f + sinf(danceGlow) * 0.4f;
        Particle* particle = Manager::GetScene()->GetGameObject<Particle>();
        particle->AddTrailParticle(m_CurrentPosition, XMFLOAT4(0.8f, 0.9f, 1.0f, 0.3f));
    }
    else if (m_State == State::EXHAUSTED || m_State == State::WAKING_UP) {
        static float shakeGlow = 0.0f;
        shakeGlow += 0.2f;
        m_GlowIntensity = 0.8f + sinf(shakeGlow) * 0.4f;
    }
    else {
        m_GlowIntensity = 1.0f;
    }
}


void SwordCursor::Draw() {
    Renderer::SetWorldViewProjection2D();

    // 设置光栅化状态
    if (m_RasterizerState) {
        Renderer::GetDeviceContext()->RSSetState(m_RasterizerState);
    }

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    MATERIAL material{};
    material.Diffuse = XMFLOAT4(m_GlowIntensity, m_GlowIntensity, m_GlowIntensity, 1.0f);
    material.Ambient = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    if (m_Texture) {
        Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
    }

    XMMATRIX world = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z) *
        XMMatrixRotationZ(m_TiltAngle) *
        XMMatrixTranslation(m_CurrentPosition.x, m_CurrentPosition.y, m_CurrentPosition.z);

    Renderer::SetWorldMatrix(world);
    Renderer::SetDepthEnable(false);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    Renderer::GetDeviceContext()->Draw(4, 0);

    Renderer::SetDepthEnable(true);
}

void SwordCursor::Release() {
    if (m_RasterizerState) {
        m_RasterizerState->Release();
        m_RasterizerState = nullptr;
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
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
}

// swordCursor.cpp

void SwordCursor::SetHovering(bool hovering) {
    bool wasHovering = m_IsHovering;
    m_IsHovering = hovering;


    // 状态改变时处理
    if (hovering && !wasHovering) {

        if (m_State == State::FLYING ||
            m_State == State::SWORD_DANCE ||
            m_State == State::EXHAUSTED ||
            m_State == State::FALLING ||
            m_State == State::WAKING_UP) {
            m_State = State::IDLE;
            m_IdleTimer = 0.0f;
        }

        // 从 IDLE 进入悬停状态
        if (m_State == State::IDLE) {
            StartHovering();
        }
    }
    else if (!hovering && wasHovering) {
        // 停止悬停 → 回到IDLE
        if (m_State == State::HOVERING) {
            m_State = State::IDLE;
            m_IdleTimer = 0.0f;
        }
    }
}

void SwordCursor::UpdateIdle() {
    m_IdleTimer += 0.016f;
    m_TargetPosition = m_LastMousePosition;

    // 空闲3秒后开始飞行
    if (m_AllowAutoFly && !m_IsHovering && m_IdleTimer > 3.0f) {
        StartFlying();
    }
}

void SwordCursor::UpdateFlying() {
    m_FlyProgress += 0.016f / m_FlyDuration;

    if (m_FlyProgress >= 1.0f) {
        // 到达目标点
        m_FlightCount++;

        if (m_FlightCount >= (4 + rand() % 4)) {
            StartSwordDance();
            return;
        }

        GenerateNewFlyTarget();
        m_FlyProgress = 0.0f;
        m_FlyDuration = 1.5f + (rand() % 100) / 100.0f; // 1.5-2.5秒
    }

    float t = m_FlyProgress;
    // EaseInOutCubic
    t = t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;

    m_TargetPosition = Vector3(
        m_FlyStartPos.x + (m_FlyEndPos.x - m_FlyStartPos.x) * t,
        m_FlyStartPos.y + (m_FlyEndPos.y - m_FlyStartPos.y) * t,
        0.0f
    );

   
}

void SwordCursor::UpdateSwordDance() {
    m_DanceProgress += 0.016f / 1.5f; // 每个动作1.5秒

    if (m_DanceProgress >= 1.0f) {
        m_DanceActionIndex++;

        if (m_DanceActionIndex >= 4) {
            StartExhausted();
            return;
        }

        // 切换到下一个动作
        m_DanceProgress = 0.0f;
        m_CurrentDance = (DanceAction)(m_DanceActionIndex % 4);

    }

    // 计算舞剑位置
    m_TargetPosition = CalculateDancePosition(m_CurrentDance, m_DanceProgress);
}
void SwordCursor::UpdateExhausted() {
    m_ShakeTimer += 0.016f;

    // 每次抖动持续0.3秒
    if (m_ShakeTimer > 0.3f) {
        m_ShakeCount++;
        m_ShakeTimer = 0.0f;

        if (m_ShakeCount >= m_MaxShakes) {
            // 抖动完成，开始下落
            StartFalling();
            return;
        }
    }

    // 计算抖动偏移
    float progress = m_ShakeTimer / 0.3f;
    Vector3 shakeOffset = CalculateShakeOffset(progress);

    m_TargetPosition = m_ShakeCenter + shakeOffset;

    const float textureBaseAngle = -XM_PI;
    m_TargetTiltAngle = (XM_PIDIV2 - textureBaseAngle) +
        (sinf(m_ShakeTimer * 30.0f) * 0.2f);  // ±11度随机抖动
}

void SwordCursor::UpdateFalling() {
    m_FallProgress += 0.016f / 1.0f;  // 1秒落下

    if (m_FallProgress >= 1.0f) {
        StartResting();
        return;
    }

    float t = m_FallProgress * m_FallProgress;

    m_TargetPosition = Vector3(
        m_FallStartPos.x,
        m_FallStartPos.y + (m_FallEndPos.y - m_FallStartPos.y) * t,
        0.0f
    );

    // 下落时逐渐水平
    const float textureBaseAngle = -XM_PI;
    float restAngle = XM_PIDIV2 - textureBaseAngle;
    m_TargetTiltAngle = restAngle * (1.0f - m_FallProgress * 0.3f);  // 轻微旋转
}
void SwordCursor::UpdateWakingUp() {
    m_ShakeTimer += 0.016f;

    if (m_ShakeTimer > 0.25f) {
        m_ShakeCount++;
        m_ShakeTimer = 0.0f;

        if (m_ShakeCount >= m_MaxShakes) {
            StartFlying();
            return;
        }
    }

    // 苏醒的抖动稍微小一点
    float progress = m_ShakeTimer / 0.25f;
    Vector3 shakeOffset = CalculateShakeOffset(progress) * 0.7f;  // 70%强度

    m_TargetPosition = m_ShakeCenter + shakeOffset;

    //抖动时剑身振动
    const float textureBaseAngle = -XM_PI;
    m_TargetTiltAngle = (XM_PIDIV2 - textureBaseAngle) +
        (sinf(m_ShakeTimer * 40.0f) * 0.15f);
}
// ====================悬停按钮状态（前刺动作）====================
void SwordCursor::UpdateHovering() {
    m_ThrustProgress += 0.016f * m_ThrustSpeed;

    // 前刺动作循环 (0 -> 1 -> 0)
    if (m_ThrustProgress >= 1.0f) {
        m_ThrustProgress = 0.0f;
    }

    m_ThrustBasePos.x = m_LastMousePosition.x;
    m_ThrustBasePos.y = m_LastMousePosition.y;

    // 计算前刺偏移（正弦波，前后移动）
    float thrustOffset = sinf(m_ThrustProgress * XM_PI) * 30.0f;  // 前刺30像素

    // 前刺方向
    m_TargetPosition = Vector3(
        m_ThrustBasePos.x + thrustOffset,
        m_ThrustBasePos.y,
        0.0f
    );

    // 前刺时保持初始角度（向右）
    m_TargetTiltAngle = m_IdleAngle;
}
void SwordCursor::UpdateResting() {
    m_RestTimer += 0.016f;

  

    // 休息5秒后重新开始飞行
    if (m_RestTimer > 5.0f) {
        StartWakingUp();
    }
}

// ==================== 状态转换函数 ====================

void SwordCursor::StartFlying() {
    m_State = State::FLYING;
    m_StateTimer = 0.0f;
    m_FlightCount = 0;

    GenerateNewFlyTarget();
    m_FlyProgress = 0.0f;
    m_FlyDuration = 2.0f;

}

void SwordCursor::StartSwordDance() {
    m_State = State::SWORD_DANCE;
    m_StateTimer = 0.0f;
    m_DanceProgress = 0.0f;
    m_DanceActionIndex = 0;
    m_CurrentDance = DanceAction::HORIZONTAL_SLASH;

    // 在当前位置附近舞剑
    m_DanceCenter = m_CurrentPosition;

}

void SwordCursor::StartResting() {
    m_State = State::RESTING;
    m_StateTimer = 0.0f;
    m_RestTimer = 0.0f;
    m_RestPosition = m_CurrentPosition;
}
void SwordCursor::StartExhausted() {
    m_State = State::EXHAUSTED;
    m_StateTimer = 0.0f;
    m_ShakeCount = 0;
    m_ShakeTimer = 0.0f;

    // 在当前位置抖动
    m_ShakeCenter = m_CurrentPosition;

}
void SwordCursor::StartHovering() {


    m_State = State::HOVERING;
    m_StateTimer = 0.0f;
    m_ThrustProgress = 0.0f;

    // 记录悬停位置作为基础位置
    m_ThrustBasePos = m_CurrentPosition;

}
void SwordCursor::StartFalling() {
    m_State = State::FALLING;
    m_StateTimer = 0.0f;
    m_FallProgress = 0.0f;

    m_FallStartPos = m_CurrentPosition;
    m_FallEndPos = Vector3(
        m_CurrentPosition.x,                    // 保持X坐标
        SCREEN_HEIGHT - 100.0f,                 // 落到屏幕下方
        0.0f
    );

}
void SwordCursor::StartWakingUp() {
    m_State = State::WAKING_UP;
    m_StateTimer = 0.0f;
    m_ShakeCount = 0;
    m_ShakeTimer = 0.0f;

    // 在休息位置抖动
    m_ShakeCenter = m_CurrentPosition;

}
// ==================== 辅助函数 ====================

void SwordCursor::GenerateNewFlyTarget() {
    m_FlyStartPos = m_CurrentPosition;

    // 生成新的随机目标
    m_FlyEndPos = Vector3(
        (rand() % (int)(SCREEN_WIDTH * 0.8f)) + SCREEN_WIDTH * 0.1f,
        (rand() % (int)(SCREEN_HEIGHT * 0.8f)) + SCREEN_HEIGHT * 0.1f,
        0.0f
    );
}

Vector3 SwordCursor::CalculateDancePosition(DanceAction action, float progress) {
    float t = progress;
    Vector3 pos = m_DanceCenter;

    switch (action) {
    case DanceAction::HORIZONTAL_SLASH: {
        // 横扫：左→右
        float x = m_DanceCenter.x - m_DanceRadius + m_DanceRadius * 2.0f * t;
        float y = m_DanceCenter.y + sinf(t * XM_PI * 2) * 20.0f; // 轻微上下
        pos = Vector3(x, y, 0.0f);
        break;
    }

    case DanceAction::THRUST: {
        // 前刺：后→前→后
        float distance = sinf(t * XM_PI) * m_DanceRadius;
        pos = Vector3(
            m_DanceCenter.x + distance,
            m_DanceCenter.y,
            0.0f
        );
        break;
    }

    case DanceAction::SPIN: {
        // 大回环：360度旋转
        float angle = t * XM_2PI * 2.0f; // 转2圈
        pos = Vector3(
            m_DanceCenter.x + cosf(angle) * m_DanceRadius,
            m_DanceCenter.y + sinf(angle) * m_DanceRadius,
            0.0f
        );
        //m_TargetTiltAngle = angle;
        break;
    }

    case DanceAction::FIGURE_EIGHT: {
        // 8字舞花
        float angle = t * XM_2PI;
        pos = Vector3(
            m_DanceCenter.x + sinf(angle) * m_DanceRadius,
            m_DanceCenter.y + sinf(angle * 2) * m_DanceRadius * 0.5f,
            0.0f
        );
        //m_TargetTiltAngle = angle * 0.5f;
        break;
    }
    }

    return pos;
}
Vector3 SwordCursor::CalculateShakeOffset(float progress) {
    // 使用多个正弦波叠加产生复杂抖动
    float shake1 = sinf(progress * XM_2PI * 3.0f);  // 快速振动
    float shake2 = sinf(progress * XM_2PI * 5.0f);  // 更快的振动
    float shake3 = cosf(progress * XM_2PI * 4.0f);  // 垂直振动

    // 衰减：抖动开始强，逐渐减弱
    float decay = 1.0f - progress;

    Vector3 offset;
    offset.x = (shake1 * 0.6f + shake2 * 0.4f) * m_ShakeIntensity * decay;
    offset.y = (shake3 * 0.5f + shake1 * 0.3f) * m_ShakeIntensity * decay * 0.5f;
    offset.z = 0.0f;

    return offset;
}
void SwordCursor::TriggerClickEffect() {
    m_GlowIntensity = 2.0f;

    // 点击时回到IDLE
    m_State = State::IDLE;
    m_IdleTimer = 0.0f;
}
Vector3 SwordCursor::ScreenToWorld(const Vector3& screenPos) {
    // 限制屏幕坐标在有效范围内
    float clampedX = max(0.0f, min((float)SCREEN_WIDTH, screenPos.x));
    float clampedY = max(0.0f, min((float)SCREEN_HEIGHT, screenPos.y));

    Vector3 worldPos;
    worldPos.x = (clampedX / SCREEN_WIDTH - 0.5f) * 20.0f;
    worldPos.y = (0.5f - clampedY / SCREEN_HEIGHT) * 15.0f;
    worldPos.z = 0.0f;

    return worldPos;
}

// 更新雪花排斥效果
void SwordCursor::UpdateSnowRepulsion() {
    // 检查雪花粒子是否存在
    if (!m_SnowParticle) {
        return;
    }

    // 判断是否需要推雪
    bool shouldRepel = (m_State == State::FLYING ||
        m_State == State::SWORD_DANCE ||
        m_State == State::HOVERING);

    if (shouldRepel) {
        // 检查飞剑是否在屏幕内
        bool inScreen = (m_CurrentPosition.x >= 0.0f &&
            m_CurrentPosition.x <= SCREEN_WIDTH &&
            m_CurrentPosition.y >= 0.0f &&
            m_CurrentPosition.y <= SCREEN_HEIGHT);

        if (!inScreen) {
            m_SnowParticle->DisableRepulsion();
            return;
        }

        // 转换为世界坐标
        Vector3 swordWorldPos = ScreenToWorld(m_CurrentPosition);

        // 设置不同状态的排斥力
        float repulsionRadius = 3.0f;
        float repulsionStrength = 0.15f;


        if (m_State == State::FLYING) {
            repulsionRadius = 3.0f;      // 原来 4.0
            repulsionStrength = 0.2f;    // 原来 0.2
        }
        else if (m_State == State::SWORD_DANCE) {
            repulsionRadius = 5.0f;     // 原来 5.0
            repulsionStrength = 0.3f;    // 原来 0.3
        }
        else if (m_State == State::HOVERING) {
            repulsionRadius = 0.25f;      // 原来 2.5
            repulsionStrength = 0.1f;    // 原来 0.1
        }
        // 应用排斥力
        m_SnowParticle->SetRepulsion(swordWorldPos, repulsionRadius, repulsionStrength);

       
    }
    else {
        // 其他状态禁用排斥
        m_SnowParticle->DisableRepulsion();
    }
}