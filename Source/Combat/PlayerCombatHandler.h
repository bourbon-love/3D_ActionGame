// ========== PlayerCombatHandler.h ==========
// プレイヤー戦闘処理統合システム
// プレイヤーの戦闘入力処理・武器攻撃管理・アニメーション制御を統合。
// 飛剣・スキルシステム・入力バッファと連携し、流動的な戦闘体験を実現する。
// 攻撃判定の発動とヒット処理を管理し、戦闘状態の出入りを制御する。
#pragma once
#include "Framework\vector3.h"
#include <string>

// Forward declarations
class PLAYER;
class FlyingSword;
class SkillSystem;
class InputBufferSystem;
class CombatAnimationManager;
class AttackSystem;
class GameObject;
class DefenseSystem;
enum class InputResult;

enum class PlayerAnimationState {
    IDLE,
    MOVING,
    ATTACKING,
    DASHING
};

class PlayerCombatHandler {
private:
    PLAYER* m_Player;
    FlyingSword* m_FlyingSword;
    SkillSystem* m_SkillSystem;
    InputBufferSystem* m_InputBuffer;
    CombatAnimationManager* m_CombatAnimManager;
    AttackSystem* m_AttackSystem;
    DefenseSystem* m_DefenseSystem;

    class Audio* m_SwingSound;
    class Audio* m_ShootSound;
    class Audio* m_HitSound;
    class Audio* m_SkillSound;

    // === Combat State ===
    bool m_IsInCombat;
    bool m_CurrentAttackHit;
    float m_CombatExitTimer;
    const float COMBAT_EXIT_DELAY = 2.0f;

    // Skill
    bool m_IsPlayingSkill;           // Is playing skill animation
    std::string m_CurrentSkillAnim;  // Current skill animation name
    float m_SkillAnimTimer;          // Skill animation timer
    float m_SkillAnimDuration;       // Skill animation total duration

    // === Weapon State Tracking ===
    bool m_IsWeaponAttacking;
    float m_CurrentAttackDuration;
    std::string m_CurrentWeaponType;

    // === Animation State ===
    PlayerAnimationState m_CurrentAnimationState;
    PlayerAnimationState m_PreviousAnimationState;
    float m_AttackAnimationTimer;
    float m_AttackAnimationDuration;
    std::string m_CurrentAttackAnimation;
    bool m_IsAttackAnimationPlaying;
    int m_AttackAnimationFrame;

public:
    PlayerCombatHandler(PLAYER* player);
    ~PlayerCombatHandler();

    // === Initialization ===
    void Initialize(FlyingSword* sword, SkillSystem* skills,
        InputBufferSystem* buffer, CombatAnimationManager* animManager,
        AttackSystem* attackSystem);

    // === Update ===
    void Update(float deltaTime);

    // === Input Handling ===
    void HandleCombatInput();
    void ProcessShootAttack();

    // === State Queries ===
    bool IsInCombat() const { return m_IsInCombat; }
    bool IsAttacking() const;
    bool IsAnyWeaponAttacking() const { return m_IsWeaponAttacking; }
    float GetAttackProgress() const;

    // === Attack Cancellation ===
    bool TryCancelWithDash();

    // === Input Buffer Configuration ===
    void ConfigureInputBuffer(float bufferWindow = 0.25f, float inputThreshold = 0.65f);

    // === Weapon Attack Notifications ===
    void NotifyWeaponAttackStart(float duration, const std::string& weaponType = "sword");
    void NotifyWeaponAttackEnd();
    FlyingSword* GetFlyingSword() const { return m_FlyingSword; }

    // === Hit Handling ===
    void HandleWeaponHit(GameObject* target, int damage, const std::string& attackName);
    void TriggerHitEffects(Vector3 hitPosition, const std::string& attackName);

    // === Animation Management ===
    void UpdateAnimationState(PlayerAnimationState newState, const Vector3& moveDirection = Vector3::Zero());
    bool ShouldEndAttackAnimation() const;
    void StartAttackAnimation(const std::string& animationName, float duration);
    void EndAttackAnimation();
    std::string GetCurrentCombatAnimation() const;
    float GetAnimationProgress() const;
    void PlaySkillAnimation(const std::string& animName, float duration);
    bool IsPlayingSkill() const { return m_IsPlayingSkill; }
    int GetCurrentComboIndex() const;
    DefenseSystem* GetDefenseSystem() const { return m_DefenseSystem; }
private:
    // === Input Processing ===
    void ProcessBasicAttack();
    void ProcessSkillInput();
    void ProcessDefenseInput();

    void UpdateCombatState(float deltaTime);
    void EnterCombat();
    void ExitCombat();

    // === Attack Execution ===
    void ExecuteCurrentWeaponAttack();
    bool CanCurrentWeaponAttack() const;

    // === Animation Helpers ===
    void TriggerPlayerCombatAnimation(int comboIndex);
    std::string GetCombatAnimationName(int comboIndex) const;
    float GetAttackDuration(int comboIndex) const;
    float GetMinimumAnimationTime(const std::string& animationName) const;
    float GetAnimationLength(const std::string& animationName) const;
    float GetAnimationSpeedMultiplier(const std::string& animationName) const;
};