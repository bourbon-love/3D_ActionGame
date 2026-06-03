// ========== EnemyAnimationManager.cpp ==========
#include "EnemyAnimationManager.h"
#include "FrameWork\gameObject.h"
#include "FrameWork\manager.h"
#include "Animation\AnimationModel.h"

EnemyAnimationManager::EnemyAnimationManager(AnimationModel* model, GameObject* owner)
    : m_AnimationModel(model), m_Owner(owner)
{
    m_CurrentState = EnemyAnimationState::IDLE;
    m_PreviousState = EnemyAnimationState::IDLE;
    m_IsAnimating = false;
    m_AnimationTimer = 0.0f;
    m_AnimationDuration = 0.0f;
    m_CurrentFrame = 0;
    m_CurrentAttackConfig = nullptr;
    m_AttackTriggered = false;
}

EnemyAnimationManager::~EnemyAnimationManager() {
    if (m_CurrentAttackConfig) {
        delete m_CurrentAttackConfig;
    }
}

void EnemyAnimationManager::Update(float deltaTime) {
    if (!m_AnimationModel) return;

    // 始终更新动画帧
    UpdateAnimationFrame(deltaTime);

    // 只有攻击动画才检查时间限制
    if (m_IsAnimating && IsAttacking()) {
        m_AnimationTimer += deltaTime;

        if (m_CurrentAttackConfig) {
            CheckAttackTiming();
        }

        if (m_AnimationTimer >= m_AnimationDuration) {
            EndCurrentAnimation();
        }
    }
    else if (m_IsAnimating && m_CurrentState == EnemyAnimationState::MOVING) {
        m_AnimationTimer += deltaTime;
    }
}

void EnemyAnimationManager::PlayAnimation(const std::string& animationName, float duration, bool loop) {
    if (!m_AnimationModel) return;

    m_IsAnimating = true;
    m_AnimationTimer = 0.0f;
    m_AnimationDuration = duration;
    m_CurrentFrame = 0;
    m_AttackTriggered = false;

    printf("Enemy playing animation: %s (%.2fs)\n", animationName.c_str(), duration);
}

void EnemyAnimationManager::TriggerAttack(const EnemyAttackConfig& config) {
    if (IsAttacking()) return; // 防止攻击重叠

    // 保存攻击配置
    if (m_CurrentAttackConfig) {
        delete m_CurrentAttackConfig;
    }
    m_CurrentAttackConfig = new EnemyAttackConfig(config);

    // 设置攻击状态
    if (config.animationName == "JumpAttack") {
        m_CurrentState = EnemyAnimationState::JUMP_ATTACKING;
    }
    else {
        m_CurrentState = EnemyAnimationState::ATTACKING;
    }

    // 播放攻击动画
    PlayAnimation(config.animationName, config.duration, false);

    printf("Enemy triggered attack: %s\n", config.animationName.c_str());
}

void EnemyAnimationManager::SetCurrentState(EnemyAnimationState state)
{
    if (m_CurrentState != state) {
        m_PreviousState = m_CurrentState;
        m_CurrentState = state;

        // 重置动画状态
        if (state == EnemyAnimationState::MOVING) {
            m_IsAnimating = true;
            m_AnimationTimer = 0.0f;
            m_AnimationDuration = 999.0f; 
        }
        else if (state == EnemyAnimationState::IDLE) {
            m_IsAnimating = false;
            m_AnimationTimer = 0.0f;
        }
    }
}

void EnemyAnimationManager::UpdateAnimationFrame(float deltaTime) {
    if (!m_AnimationModel) return;

    // 根据状态选择动画
    std::string animName;
    switch (m_CurrentState) {
    case EnemyAnimationState::MOVING:
        animName = "ManWalking";
        break;
    case EnemyAnimationState::ATTACKING:
        animName = m_CurrentAttackConfig ? m_CurrentAttackConfig->animationName : "Punch";
        break;
    case EnemyAnimationState::JUMP_ATTACKING:
        animName = "JumpAttack";
        break;
    case EnemyAnimationState::IDLE:
    default:
        animName = "Idle"; 
        break;
    }

    // 计算动画帧
    if (m_CurrentState == EnemyAnimationState::MOVING) {
        // 移动动画使用简单的循环帧
        static int walkFrame = 0;
        walkFrame++;
        if (walkFrame > 60) walkFrame = 0; // 1秒循环
        m_CurrentFrame = walkFrame;
    }
    else if (IsAttacking()) {
        // 攻击动画使用时间计算
        float progress = m_AnimationTimer / m_AnimationDuration;
        int totalFrames = (int)(m_AnimationDuration * 60.0f);
        m_CurrentFrame = (int)(progress * totalFrames);
        m_CurrentFrame = std::max(0, std::min(m_CurrentFrame, totalFrames - 1));
    }
    else {
        // 待机状态 - 使用缓慢的动画循环
        static int idleFrame = 0;
        idleFrame++;
        if (idleFrame > 120) idleFrame = 0; // 2秒循环，比较慢
        m_CurrentFrame = idleFrame;
    }


    m_AnimationModel->Update(animName.c_str(), m_CurrentFrame);
}

void EnemyAnimationManager::CheckAttackTiming() {
    if (!m_CurrentAttackConfig || m_AttackTriggered) return;

    float currentTime = m_AnimationTimer;

    // 检查是否到了攻击判定时间
    if (currentTime >= m_CurrentAttackConfig->attackStartTime &&
        currentTime <= m_CurrentAttackConfig->attackEndTime) {

        m_AttackTriggered = true;

        // 触发攻击效果回调
        if (m_OnAttackHit) {
            m_OnAttackHit(m_CurrentAttackConfig->damage,
                m_CurrentAttackConfig->range,
                m_CurrentAttackConfig->animationName);
        }

        printf("Enemy attack hit triggered! Damage: %d, Range: %.1f\n",
            m_CurrentAttackConfig->damage, m_CurrentAttackConfig->range);
    }
}

void EnemyAnimationManager::EndCurrentAnimation() {
    m_IsAnimating = false;
    m_PreviousState = m_CurrentState;
    m_CurrentState = EnemyAnimationState::IDLE;
    m_AnimationTimer = 0.0f;
    m_AttackTriggered = false;

    if (m_CurrentAttackConfig) {
        delete m_CurrentAttackConfig;
        m_CurrentAttackConfig = nullptr;
    }

    if (m_OnAnimationEnd) {
        m_OnAnimationEnd();
    }

    printf("Enemy animation ended, returning to idle\n");
}

float EnemyAnimationManager::GetAnimationProgress() const {
    if (m_AnimationDuration <= 0.0f) return 1.0f;
    return m_AnimationTimer / m_AnimationDuration;
}