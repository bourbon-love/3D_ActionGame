// ========== EnemyAnimationManager.h ==========
#pragma once
#include <string>
#include <functional>
#include "FrameWork\vector3.h"

class AnimationModel;
class GameObject;

// 敌人动画状态
enum class EnemyAnimationState {
    IDLE,
    MOVING,
    ATTACKING,
    JUMP_ATTACKING,
    ENRAGED,
    PHASE_TRANSITION
};

// 攻击动画配置
struct EnemyAttackConfig {
    std::string animationName;
    float duration;
    float attackStartTime;    // 攻击判定开始时间
    float attackEndTime;      // 攻击判定结束时间
    int damage;
    float range;
    bool hasMovement;         // 是否包含位移
    Vector3 movementOffset;   // 位移量
};

class EnemyAnimationManager {
private:
    AnimationModel* m_AnimationModel;
    GameObject* m_Owner;

    // 动画状态
    EnemyAnimationState m_CurrentState;
    EnemyAnimationState m_PreviousState;
    bool m_IsAnimating;
    float m_AnimationTimer;
    float m_AnimationDuration;
    int m_CurrentFrame;

    // 攻击相关
    EnemyAttackConfig* m_CurrentAttackConfig;
    bool m_AttackTriggered;

    // 回调函数
    std::function<void(int, float, const std::string&)> m_OnAttackHit;
    std::function<void()> m_OnAnimationEnd;

public:
    EnemyAnimationManager(AnimationModel* model, GameObject* owner);
    ~EnemyAnimationManager();

    // 主要接口
    void Update(float deltaTime);
    void PlayAnimation(const std::string& animationName, float duration, bool loop = true);
    void TriggerAttack(const EnemyAttackConfig& config);

    // 状态查询
    bool IsAttacking() const {
        return m_CurrentState == EnemyAnimationState::ATTACKING ||
            m_CurrentState == EnemyAnimationState::JUMP_ATTACKING;
    }
    bool IsAnimating() const { return m_IsAnimating; }
    EnemyAnimationState GetCurrentState() const { return m_CurrentState; }
    float GetAnimationProgress() const;

    // 回调设置
    void SetOnAttackHit(std::function<void(int, float, const std::string&)> callback) { m_OnAttackHit = callback; }
    void SetOnAnimationEnd(std::function<void()> callback) { m_OnAnimationEnd = callback; }

    void SetCurrentState(EnemyAnimationState state);
    bool IsInState(EnemyAnimationState state) const { return m_CurrentState == state; }
private:
    void UpdateAnimationFrame(float deltaTime);
    void CheckAttackTiming();
    void EndCurrentAnimation();
};