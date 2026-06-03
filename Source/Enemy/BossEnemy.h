#pragma once
#include "Enemy.h"
#include <map>
#include <string>
#include <memory>
#include "BossCombat/BossAttackSystem.h"

class BossHealthBar;
class BossDefenceBar;
class ParryDebugIndicator;
class PLAYER;

class Boss : public Enemy
{
private:
    enum class BossPhase {
        PHASE_1, PHASE_2, PHASE_3
    };

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Boss 阶段管理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    BossPhase m_CurrentPhase;
    float m_PhaseTimer;
    bool m_IsCharging;
    float m_ChargeTimer;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 死亡相关
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float m_VictoryTimer;
    bool m_IsDying;
    float m_DeathStartY;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // UI
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    BossHealthBar* m_BossHealthBar;
    BossDefenceBar* m_BossDefenceBar;
    ParryDebugIndicator* m_ParryIndicator;

    bool m_IsDefenseBroken;
    float m_DefenseBreakTimer;
    float m_DefenseBreakDuration;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 攻击系统
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    std::unique_ptr<BossAttackSystem> m_AttackSystem;
    static bool s_ParryDebugMode;
    bool m_IsInParryWindow;
    bool m_IsPositionLocked;
    Vector3 m_LockedPosition;

    class Audio* m_BossBGM;
    bool m_IsBossBGMPlaying;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 动画混合相关
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    std::string m_CurrentAnimation;
    std::string m_PreviousAnimation;
    int m_PreviousFrame;
    float m_BlendTimer;
    float m_BlendDuration;
    bool m_IsBlending;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 动画时长缓存
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    std::map<std::string, float> m_AnimationDurations;
    int m_DeathAnimFrameCount;
    int m_DeathAnimCurrentFrame;

    void UpdateDeathSequence(float deltaTime);
    void UpdateDefenseBreak(float deltaTime);
    void UpdatePlayerDetection(PLAYER* player);
    void UpdateMovement(PLAYER* player, float distance);
    void UpdateAttackLogic(PLAYER* player, float distance);
    void UpdateAnimationState();
    void UpdateUIAndColliders();

public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    void SetupBossCollider();
    void TakeDamage(int damage) override;
    void TakeDefenseDamage(int defenseDamage);
    void OnParried(int postureDamage = 15);
    void TriggerDeath();

    bool IsDefenseBroken() const { return m_IsDefenseBroken; }

    void UpdateBossPhase();
    void SwitchAnimation(const std::string& newAnimation);
    virtual bool IsAlive() const override;
    void RegisterAttacks();

    void LockPosition(const Vector3& pos) {
        m_IsPositionLocked = true;
        m_LockedPosition = pos;
    }

    void UnlockPosition() {
        m_IsPositionLocked = false;
    }

    bool IsPositionLocked() const {
        return m_IsPositionLocked;
    }

    BossAttackSystem* GetAttackSystem() { return m_AttackSystem.get(); }
    static void ToggleParryDebugMode();
    static bool IsParryDebugMode() { return s_ParryDebugMode; }
    void UpdateParryDebug();

protected:
    void UpdateAI() override;
};