#pragma once
#include "Framework/gameObject.h"
#include <string>
#include <functional>

class Boss;
class AttackWarning;
class Collider;
enum class WarningShape;

// 攻击阶段
enum class AttackPhase {
    IDLE,           // 空闲
    TELEGRAPH,      // 前摇/警示阶段
    WINDUP,         // 蓄力阶段
    ACTIVE,         // 攻击判定阶段
    RECOVERY,       // 后摇/恢复阶段
    COMPLETE        // 完成
};

// 攻击配置
struct AttackConfig {
    std::string animationName;      // 动画名称
    float telegraphDuration;        // 前摇时长（显示警示）
    float windupDuration;           // 蓄力时长
    float activeDuration;           // 攻击判定时长
    float recoveryDuration;         // 后摇时长

    int damage;                     // 伤害
    float range;                    // 攻击范围
    float angle;                    // 攻击角度（扇形攻击用）

    Vector3 warningColor;           // 警示颜色 (RGB)
    bool canBeParried;              // 是否可以完美防御
    bool canBeDodged;               // 是否可以闪避
    float parryWindowStart;  
    float parryWindowEnd;
    bool isCombo;                          // 是否是连击
    std::vector<std::string> comboChain;   // 连击动画链
    float comboPauseDuration;              // 连击间隔时间

    WarningShape warningShape;
};

// 攻击模式基类
class BossAttackPattern {
protected:
    Boss* m_Boss;
    AttackConfig m_Config;
    AttackPhase m_CurrentPhase;
    float m_PhaseTimer;
    int m_CurrentFrame;       // 当前帧
    float m_FrameTimer;
    AttackWarning* m_Warning;       // 攻击警示
    Collider* m_HitBox;       // 攻击判定碰撞体
    Vector3 m_LockedPosition;      // 锁定的攻击中心位置
    float m_LockedRotationY;       // 锁定的Boss朝向
    bool m_IsDirectionLocked;      // 方向是否已锁定
    bool m_HasHit;                  // 是否已命中（防止重复判定）
    int m_ComboIndex;              // 当前连击第几段
    float m_ComboPauseTimer;       // 连击间隔计时器
    bool m_IsInComboPause;         // 是否在连击间隔中
    bool m_IsJumpAttack;              // 是否是跳跃攻击
    Vector3 m_JumpTargetPosition;     // 跳跃目标位置
    bool m_HasSavedJumpTarget;        // 是否已保存目标位置

    virtual Vector3 CalculateHitboxPosition();
public:
    BossAttackPattern(Boss* boss, const AttackConfig& config);
    virtual ~BossAttackPattern();

    // 核心更新
    virtual void Update(float deltaTime);

    // 阶段处理
    virtual void OnTelegraphStart();    // 进入前摇
    virtual void OnWindupStart();       // 进入蓄力
    virtual void OnActiveStart();       // 进入攻击判定
    virtual void OnRecoveryStart();     // 进入后摇
    virtual void OnComplete();          // 攻击完成

    // 碰撞检测
    virtual void CheckHit();
    virtual void OnHitPlayer();

    // 状态查询
    bool IsComplete() const { return m_CurrentPhase == AttackPhase::COMPLETE; }
    bool IsInParryWindow() const;
    AttackPhase GetPhase() const { return m_CurrentPhase; }
    std::string GetAnimationName() const { return m_Config.animationName; }
    int GetCurrentFrame() const { return m_CurrentFrame; }
    bool ShouldUpdateBossAnimation() const {
        return m_CurrentPhase != AttackPhase::IDLE &&
            m_CurrentPhase != AttackPhase::COMPLETE;
    }

    std::string GetCurrentAnimationName() const {
      /*  if (m_Config.isCombo && m_ComboIndex < m_Config.comboChain.size()) {
            return m_Config.comboChain[m_ComboIndex];
        }*/
        return m_Config.animationName;
    }

    bool IsInComboPause() const { return m_IsInComboPause; }

    // 外部控制
    virtual void OnPlayerPerfectParry();   // 完美格挡
    virtual void OnPlayerNormalBlock();    // 普通防御

    void Cancel();  // 取消攻击
    void UpdateWarningPosition();
    void LockAttackDirection();
    const AttackConfig* GetConfig() const { return &m_Config; }
    float GetPhaseProgress() const {
        float duration = 0.0f;
        switch (m_CurrentPhase) {
        case AttackPhase::TELEGRAPH: duration = m_Config.telegraphDuration; break;
        case AttackPhase::WINDUP: duration = m_Config.windupDuration; break;
        case AttackPhase::ACTIVE: duration = m_Config.activeDuration; break;
        case AttackPhase::RECOVERY: duration = m_Config.recoveryDuration; break;
        default: return 0.0f;
        }
        return (duration > 0.0f) ? (m_PhaseTimer / duration) : 0.0f;
    }
    bool IsJumpAttack() const { return m_IsJumpAttack; }
    Vector3 GetJumpTargetPosition() const { return m_JumpTargetPosition; }
    bool HasJumpTarget() const { return m_HasSavedJumpTarget; }
};