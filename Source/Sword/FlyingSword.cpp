// ========== FlyingSword.cpp  ==========
#include "FrameWork\main.h"
#include "FlyingSword.h"
#include "SwordMovementController.h"
#include "SwordAnimationManager.h"
#include "SwordAttackSystem.h"
#include "SwordCollisionHandler.h"
#include "Sword\SwordEffectsManager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\modelRenderer.h"
#include "FrameWork\input.h"
#include "FrameWork\manager.h"
#include "FrameWork\player.h"
void FlyingSword::Init() {
    // === 初始化渲染组件 ===
    InitializeRenderingComponents();

    // === 初始化状态参数 ===
    InitializeStateParameters();

    // === 初始化模块 ===
    InitializeModules();

    // === 标记初始化完成 ===
    m_IsInitialized = true;
}

void FlyingSword::Draw() {
    /* if (m_IsFlyingAway || m_IsFlyingBack) {
         return;
     }*/

    if (!m_ModelRenderer) return;

    // 设置着色器
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 计算世界矩阵
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

    Renderer::SetWorldMatrix(world);
    m_ModelRenderer->Draw();
}

void FlyingSword::Update() {

    if (!m_IsInitialized) return;

    float deltaTime = Manager::GetDeltaTime();
    m_StateTimer += deltaTime;

    if (!m_IsInDefenseMode && m_SwordState == SwordState::Following) {
        // 正常情况，继续
    }

    if (m_IsInDefenseMode) {
        // 防御时完全由DefenseSystem控制
        // 跳过所有正常逻辑
        return;
    }

    if (m_IsFlyingAway || m_IsFlyingBack) {
        UpdateFlyAnimation(deltaTime);
        return;  // 飞行中不执行其他逻辑
    }
    if (m_SwordState == SwordState::Attacking ||
        m_SwordState == SwordState::Returning ||
        m_SwordState == SwordState::Preparing) {
        // 确保防御模式已关闭
        if (m_IsInDefenseMode) {
            printf("[FlyingSword] ⚠️ Defense mode active during attack - forcing off!\n");
            m_IsInDefenseMode = false;
        }
    }
    // === 更新状态机 ===
    UpdateStateMachine();

    // === 更新所有模块 ===
    UpdateModules(deltaTime);

    // === 同步模块状态 ===
    SynchronizeModules();

    // 更新特效
    if (m_EffectsManager) {
        m_EffectsManager->Update(deltaTime);
    }
    else {
        static int noEffectsCounter = 0;
        if (++noEffectsCounter % 60 == 0) {
            printf("    EffectsManager is NULL!\n");
        }
    }
}

void FlyingSword::Release() {
    static bool isReleasing = false;
    if (isReleasing) {
        printf("WARNING: FlyingSword::Release() - Already releasing, skipping\n");
        return;
    }
    isReleasing = true;

    printf("FlyingSword::Release() - Start cleanup\n");

    try {
        // === 1. 停止所有活动状态 ===
        if (m_AttackSystem) {
            m_AttackSystem->StopAttack();
            m_AttackSystem->SetAttackSystem(nullptr); 
        }

        // === 2. 清理碰撞体（最高优先级）===
        if (m_CollisionHandler) {
            printf("  -> Cleaning collision handler\n");
            // 通过公共接口安全清理碰撞体
            m_CollisionHandler->SafeCleanupCollider();
        }

        // === 3. 清理模块 ===
        printf("  -> Cleaning modules\n");
        CleanupModules();

        // === 4. 清理渲染组件 ===
        printf("  -> Cleaning rendering components\n");
        CleanupRenderingComponents();

        printf("FlyingSword::Release() - Cleanup complete\n");
    }
    catch (...) {
        printf("ERROR: Exception in FlyingSword::Release()\n");
    }

    isReleasing = false;
}
// === 主要控制接口实现 ===

bool FlyingSword::TriggerAttack() {
    if (!m_AttackSystem) return false;

    return m_AttackSystem->TriggerAttack();
}

bool FlyingSword::CanAttack() const {
    if (!m_AttackSystem) return false;

    return m_AttackSystem->CanAttack();
}

bool FlyingSword::IsAttacking() const {
    return m_SwordState != SwordState::Following;
}

void FlyingSword::ResetCombo() {
    if (m_AttackSystem) {
        m_AttackSystem->ResetCombo();
    }
}

void FlyingSword::RecallSword() {
    // 强制回到Following状态
    TransitionToState(SwordState::Following);

    if (m_MovementController) {
        Vector3 defaultPos = m_MovementController->GetDefaultFollowPosition();
        m_Position = defaultPos;
    }

    m_Rotation = Vector3(0.0f, 0.0f, XM_PI / 2);

    // 重置攻击状态
    ResetCombo();

}

// === 玩家交互接口实现 ===

void FlyingSword::SetPlayerTransform(const Vector3& position, const Vector3& rotation) {
    m_PlayerPosition = position;
    m_PlayerRotation = rotation;

    // 同步到所有模块
    if (m_MovementController) {
        m_MovementController->SetPlayerTransform(position, rotation);
    }
    if (m_AnimationManager) {
        m_AnimationManager->SetPlayerTransform(position, rotation);
    }
    if (m_AttackSystem) {
        m_AttackSystem->SetPlayerTransform(position, rotation);
    }
}

void FlyingSword::SetAttackSystem(AttackSystem* attackSystem) {
    if (m_AttackSystem) {
        m_AttackSystem->SetAttackSystem(attackSystem);
    }
}

// === 配置接口实现 ===

void FlyingSword::SetDefenseTransform(const Vector3& position, const Vector3& rotation)
{
    m_Position = position;
    m_Rotation = rotation;
}

void FlyingSword::SetFollowOffset(const Vector3& offset) {
    if (m_MovementController) {
        m_MovementController->SetFollowOffset(offset);
    }
}

void FlyingSword::SetFloating(bool enable, float amplitude, float speed) {
    if (m_MovementController) {
        m_MovementController->SetFloating(enable, amplitude, speed);
    }
}

void FlyingSword::SetSpinning(bool enable, const Vector3& rotSpeed) {
    if (m_AnimationManager) {
        m_AnimationManager->SetSpinning(enable, rotSpeed);
    }
}

// === 状态查询接口实现 ===

bool FlyingSword::IsSpinning() const {
    if (m_AnimationManager) {
        return m_AnimationManager->IsSpinning();
    }
    return false;
}

// === 特效接口实现 ===

void FlyingSword::EnableTrailEffect(bool enable) {
    if (m_EffectsManager) {
        m_EffectsManager->EnableTrailEffect(enable);
    }
}

void FlyingSword::TriggerHitEffect(const Vector3& position, const std::string& attackType) {
    if (m_EffectsManager) {
        m_EffectsManager->TriggerHitEffect(position, attackType);
    }
}


void FlyingSword::InitializeRenderingComponents() {
    // 加载模型
    m_ModelRenderer = new ModelRenderer();
    m_ModelRenderer->Load("asset\\model\\sword_5.obj");

    // 创建着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

}

void FlyingSword::InitializeModules() {
    // === 创建各个模块 ===
    m_MovementController = new SwordMovementController(this);
    m_AnimationManager = new SwordAnimationManager(this);
    m_AttackSystem = new SwordAttackSystem(this);
    m_CollisionHandler = new SwordCollisionHandler(this);
    m_EffectsManager = new SwordEffectsManager(this);

    if (m_EffectsManager) {
        printf(" SwordEffectsManager created: %p\n", m_EffectsManager);
    }
    else {
        printf("SwordEffectsManager creation FAILED!\n");
    }
    // === 设置模块间的依赖关系 ===
    if (m_CollisionHandler) {
        m_CollisionHandler->SetupSwordCollider();
    }

    // === 初始化攻击持续时间配置 ===
    if (m_AnimationManager) {
        float durations[6] = { 0.35f, 0.55f, 0.6f, 0.8f, 2.0f, 2.5f };
        m_AnimationManager->SetAttackDurations(durations);
    }

}

void FlyingSword::InitializeStateParameters() {
    // === 状态机初始化 ===
    m_SwordState = SwordState::Following;
    m_StateTimer = 0.0f;
    m_IsInitialized = false;

    // === 状态转换参数 ===
    m_PrepareTime = 0.2f;
    m_ReturnTime = 0.4f;
    m_ComboWaitTime = 4.0f;
    m_ComboWaitTimer = 0.0f;

    // === 位置初始化 ===
    m_PlayerPosition = Vector3::Zero();
    m_PlayerRotation = Vector3::Zero();
    m_IsFlyingAway = false;
    m_IsFlyingBack = false;
    m_IsInDefenseMode = false;
    m_FlyAnimTimer = 0.0f;
    m_FlyAnimDuration = 7.0f;  // 2秒动画
    m_FlyStartPos = Vector3::Zero();
    m_FlyTargetPos = Vector3::Zero();
}

void FlyingSword::UpdateStateMachine() {
    SwordState previousState = m_SwordState;

    switch (m_SwordState) {
    case SwordState::Following:
        UpdateFollowing();
        break;
    case SwordState::Preparing:
        UpdatePreparing();
        break;
    case SwordState::Attacking:
        UpdateAttacking();
        break;
    case SwordState::Returning:
        UpdateReturning();
        break;
    case SwordState::Combo:
        UpdateComboWaiting();
        break;
    }

    // 记录状态转换
    if (previousState != m_SwordState) {
        LogStateTransition(previousState, m_SwordState);
    }
}

void FlyingSword::UpdateFollowing() {

    if (m_IsFlyingAway || m_IsFlyingBack) {
        return;
    }

    if (m_MovementController) {
        m_MovementController->UpdateFollowing();
    }
}

void FlyingSword::UpdatePreparing() {
    if (m_MovementController) {
        float progress = m_StateTimer / m_PrepareTime;
        m_MovementController->UpdatePreparing(progress);
    }

    if (m_StateTimer >= m_PrepareTime) {
        TransitionToState(SwordState::Attacking);
    }
}

void FlyingSword::UpdateAttacking() {
  
  

    if (ShouldTransitionToCombo()) {
        TransitionToState(SwordState::Combo);
    }
    else if (ShouldTransitionToReturning()) {
        TransitionToState(SwordState::Returning);
    }
}

void FlyingSword::UpdateReturning() {
    if (m_MovementController) {
        m_MovementController->UpdateReturning();
    }

    if (m_StateTimer >= m_ReturnTime) {
        TransitionToState(SwordState::Following);
    }
}

void FlyingSword::UpdateComboWaiting() {
    m_ComboWaitTimer += Manager::GetDeltaTime();

    if (m_ComboWaitTimer >= m_ComboWaitTime) {
        TransitionToState(SwordState::Returning);
        ResetCombo();
    }
}

void FlyingSword::TransitionToState(SwordState newState) {
    if (!IsValidTransition(m_SwordState, newState)) {
        return;
    }

    SwordState oldState = m_SwordState;
    m_SwordState = newState;
    m_StateTimer = 0.0f;

    switch (newState) {
    case SwordState::Following:
        if (m_CollisionHandler) {
            m_CollisionHandler->DeactivateCollider();
        }

        if (m_EffectsManager) {
            m_EffectsManager->EnableTrailEffect(false);
            m_EffectsManager->StopAttackAura();
        }
        break;

    case SwordState::Returning:
        //  返回时也禁用碰撞体
        if (m_CollisionHandler) {
            m_CollisionHandler->DeactivateCollider();
        }

        if (m_MovementController) {
            m_MovementController->SetStartPosition(m_Position);
            Vector3 followPos = m_MovementController->GetFollowPosition();
            m_MovementController->SetTargetPosition(followPos);
        }
        break;

    case SwordState::Preparing:
        if (m_EffectsManager) {
            m_EffectsManager->EnableTrailEffect(true);
        }
        break;

    case SwordState::Attacking:
        // 攻击状态的初始化由 AttackSystem 处理
        break;

    case SwordState::Combo:
        m_ComboWaitTimer = 0.0f;
        break;
    }
}


void FlyingSword::UpdateModules(float deltaTime) {
    if (m_MovementController) {
        m_MovementController->Update(deltaTime);
    }
    if (m_AnimationManager) {
        m_AnimationManager->Update(deltaTime);
    }
    if (m_AttackSystem) {
        m_AttackSystem->Update(deltaTime);
    }
    if (m_CollisionHandler) {
        m_CollisionHandler->Update(deltaTime);
    }

    // 更新特效
    if (m_EffectsManager) {
        
        m_EffectsManager->Update(deltaTime);
    }
    else {
            printf("    EffectsManager is NULL!\n");
    }
   
}

void FlyingSword::SynchronizeModules() {
    // 同步各模块之间的状态
}

void FlyingSword::FlyAway()
{
    if (m_IsFlyingAway || m_IsFlyingBack) {
        return;  // 已经在飞行中
    }

    printf("[FlyingSword] Flying away from player...\n");

    m_IsFlyingAway = true;
    m_FlyAnimTimer = 0.0f;
    m_FlyStartPos = m_Position;

    // 目标位置: 当前位置上方100米
    m_FlyTargetPos = m_Position + Vector3(0.0f, 100.0f, 0.0f);
}

void FlyingSword::FlyBack()
{
    if (m_IsFlyingAway || m_IsFlyingBack) {
        return;
    }

    printf("[FlyingSword] Flying back to player...\n");

    m_IsFlyingBack = true;
    m_FlyAnimTimer = 0.0f;

    // 从上方飞回
    m_FlyStartPos = m_PlayerPosition + Vector3(0.0f, 100.0f, 0.0f);
    m_FlyTargetPos = m_PlayerPosition;  // 飞回玩家身边

    // 设置起始位置
    m_Position = m_FlyStartPos;
}

void FlyingSword::UpdateFlyAnimation(float deltaTime) {
    if (!m_IsFlyingAway && !m_IsFlyingBack) {
        return;
    }

    m_FlyAnimTimer += deltaTime;
    float progress = m_FlyAnimTimer / m_FlyAnimDuration;

    if (progress >= 1.0f) {
        progress = 1.0f;

        //动画完成
        if (m_IsFlyingAway) {
            m_IsFlyingAway = false;
            printf("[FlyingSword] Fly away complete, hiding sword\n");
            // 可以选择隐藏剑(如果需要)
        }
        else if (m_IsFlyingBack) {
            m_IsFlyingBack = false;
            printf("[FlyingSword] Fly back complete, sword ready\n");
        }
    }

    float t = progress;
    if (t < 0.5f) {
        t = 2.0f * t * t;  // EaseIn
    }
    else {
        t = 1.0f - 2.0f * (1.0f - t) * (1.0f - t);  // EaseOut
    }

    // ⭐ 插值位置
    m_Position.x = m_FlyStartPos.x + (m_FlyTargetPos.x - m_FlyStartPos.x) * t;
    m_Position.y = m_FlyStartPos.y + (m_FlyTargetPos.y - m_FlyStartPos.y) * t;
    m_Position.z = m_FlyStartPos.z + (m_FlyTargetPos.z - m_FlyStartPos.z) * t;

}

bool FlyingSword::ShouldTransitionToAttacking() {
    // 由 AttackSystem 的 TriggerAttack 来决定
    return false;
}

bool FlyingSword::ShouldTransitionToReturning() {
    if (!m_AttackSystem) return true;

    // 检查攻击是否完成且不在连击状态
    return !m_AttackSystem->IsInCombo();
}

bool FlyingSword::ShouldTransitionToCombo() {
    if (!m_AttackSystem) return false;

    // 检查是否在连击状态
    return m_AttackSystem->IsInCombo();
}

void FlyingSword::CleanupRenderingComponents() {
    if (m_ModelRenderer) {
        delete m_ModelRenderer;
        m_ModelRenderer = nullptr;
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

void FlyingSword::CleanupModules() {

    printf("    -> CleanupModules start\n");

    // 1. 先清理碰撞处理器 - 包含碰撞体
    if (m_CollisionHandler) {
        printf("      -> Deleting CollisionHandler\n");
        try {
            delete m_CollisionHandler;
            m_CollisionHandler = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting CollisionHandler\n");
            m_CollisionHandler = nullptr;
        }
    }

    // 2. 清理攻击系统
    if (m_AttackSystem) {
        printf("      -> Deleting AttackSystem\n");
        try {
            delete m_AttackSystem;
            m_AttackSystem = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting AttackSystem\n");
            m_AttackSystem = nullptr;
        }
    }

    // 3. 清理特效管理器
    if (m_EffectsManager) {
        printf("      -> Deleting EffectsManager\n");
        try {
            delete m_EffectsManager;
            m_EffectsManager = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting EffectsManager\n");
            m_EffectsManager = nullptr;
        }
    }

    // 4. 清理动画管理器
    if (m_AnimationManager) {
        printf("      -> Deleting AnimationManager\n");
        try {
            delete m_AnimationManager;
            m_AnimationManager = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting AnimationManager\n");
            m_AnimationManager = nullptr;
        }
    }

    // 5. 清理移动控制器
    if (m_MovementController) {
        printf("      -> Deleting MovementController\n");
        try {
            delete m_MovementController;
            m_MovementController = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting MovementController\n");
            m_MovementController = nullptr;
        }
    }

    // 6. 清理五行光环
    if (m_WuXingAura) {
        printf("      -> Deleting WuXingAura\n");
        try {
            delete m_WuXingAura;
            m_WuXingAura = nullptr;
        }
        catch (...) {
            printf("      -> Exception deleting WuXingAura\n");
            m_WuXingAura = nullptr;
        }
    }

    printf("    -> CleanupModules complete\n");
}

bool FlyingSword::IsValidTransition(SwordState from, SwordState to) const {
    // 定义有效的状态转换
    switch (from) {
    case SwordState::Following:
        return to == SwordState::Preparing;
    case SwordState::Preparing:
        return to == SwordState::Attacking;
    case SwordState::Attacking:
        return to == SwordState::Combo || to == SwordState::Returning;
    case SwordState::Combo:
        return to == SwordState::Attacking || to == SwordState::Returning;
    case SwordState::Returning:
        return to == SwordState::Following;
    default:
        return false;
    }
}

void FlyingSword::LogStateTransition(SwordState from, SwordState to) const {
    const char* stateNames[] = { "Following", "Preparing", "Attacking", "Returning", "Combo" };
    printf(" State transition: %s -> %s\n",
        stateNames[(int)from], stateNames[(int)to]);
}