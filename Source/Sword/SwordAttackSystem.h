// ========== SwordAttackSystem.h ==========
// 飛剣攻撃ロジック制御システム
// 連撃管理・攻撃実行・万剣斉発スキルなど攻撃に関する全ての制御を担当。
// 連撃カウントとクールダウンタイマーを管理し、適切な攻撃遷移を実現する。
// 攻撃完了保護機構により、アニメーション途中での意図しない攻撃キャンセルを防ぐ。
#pragma once
#include "FrameWork\vector3.h"
#include <string>
#include <functional>

// 前向声明
class FlyingSword;
class AttackSystem;
class PLAYER;

// 攻击类型枚举
enum class SwordAttackType {
    // casic
    Thrust,
    Uppercut,
    Sweep,
    CircleSweep,

    // skill
    UltimateSkill   // 万剑齐发
};

enum class AttackMode {
    BASIC_COMBAT,
    SKILL
};
// 万剑齐发状态
struct BarrageState {
    bool isActive;
    int strikeCount;
    float timer;
    float nextStrikeTime;
    float interval;
    int maxStrikes;
    Vector3 startPos;
    Vector3 direction;
};

class SwordAttackSystem {
public:
    SwordAttackSystem(FlyingSword* sword);
    ~SwordAttackSystem();

    // === 主要攻击接口 ===
    void Update(float deltaTime);
    bool TriggerAttack();
    void TriggerSkillAttack(const std::string& attackName, int damage);
    bool CanAttack() const;
    void StopAttack();

    // === 连击系统 ===
    void ResetCombo();
    int GetComboCount() const { return m_ComboCount; }
    bool IsInCombo() const { return m_ComboTimer > 0.0f; }

    // === 状态查询 ===
    bool IsAttacking() const;
    SwordAttackType GetCurrentAttackType() const;
    int GetCurrentDamage() const { return m_CurrentAttackDamage; }
    std::string GetCurrentAttackName() const;

    // === 配置接口 ===
    void SetAttackSystem(AttackSystem* attackSystem) { m_AttackSystem = attackSystem; }
    void SetPlayerTransform(const Vector3& position, const Vector3& rotation);
    void SetAttackCompletionLock(bool locked) { m_IsAttackCompletionLocked = locked; }

    // === 攻击完成保护 ===
    bool IsAttackCompletionLocked() const { return m_IsAttackCompletionLocked; }
    void UpdateCompletionLock(float progress, int attackIndex);

    // === 万剑齐发系统 ===
    const BarrageState& GetBarrageState() const { return m_BarrageState; }
    void UpdateBarrageAttack();
    void SetupBarrageAttack();
    bool IsBarrageActive() const { return m_BarrageState.isActive; }

private:
    // === 核心引用 ===
    FlyingSword* m_Sword;
    AttackSystem* m_AttackSystem;

    // === 攻击模式 ===
    AttackMode m_CurrentMode;

    // === 连击状态 ===
    int m_ComboCount;
    float m_ComboTimer;
    float m_ComboCooldown;
    bool m_IsAttackCompletionLocked;
    float m_CompletionLockProgress;

    // === 玩家状态 ===
    Vector3 m_PlayerPosition;
    Vector3 m_PlayerRotation;

    // === 攻击参数 ===
    int m_CurrentAttackDamage;
    std::string m_CurrentAttackName;
    float m_AttackDurations[5];
	// === 攻击状态 ===
    float m_AttackActiveTimer;      // 碰撞体激活倒计时
    float m_AttackActiveDuration;   // 碰撞体激活总时长
    // === 万剑齐发状态 ===
    BarrageState m_BarrageState;

    // === 攻击配置 ===
    struct AttackConfig {
        std::string name;
        int damage;
        float duration;
        std::function<void(SwordAttackSystem*)> setupFunction;
    };
    AttackConfig m_AttackConfigs[5];
    // 基础连击配置
    struct ComboConfig {
        const char* name;
        int damage;
        float duration;
        bool hasAOE;
        float aoeRadius;
    };
    static const ComboConfig s_BasicCombos[4];

    // 技能配置
    struct SkillConfig {
        const char* name;
        int damage;
        float duration;
        bool hasAOE;
        float aoeRadius;
    };
    static const SkillConfig s_Skills[1];
private:
    // === 攻击触发方法 ===
    void ExecuteAttackByCombo();
    void SetupAttackConfig(int comboIndex);
    void NotifyAttackStart(float duration, const std::string& weaponType);
    void NotifyAttackEnd();

    // === 攻击类型设置 ===
    void SetupThrustAttack(int comboIndex);
    void SetupUppercutAttack();
    void SetupSweepAttack();
    void SetupCircleSweepAttack();

    // === 万剑齐发方法 ===
    void InitializeBarrageAttack();
    void ExecuteBarrageStrike();
    void ScheduleNextBarrageStrike();
    void ResetBarrageAttack();

    // === 辅助方法 ===
    Vector3 GetAttackDirection() const;
    Vector3 GetAttackPoint() const;
    bool ShouldApplyCompletionLock(int attackIndex, float progress) const;
    void InitializeAttackConfigs();
};