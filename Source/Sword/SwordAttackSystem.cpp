// ========== SwordAttackSystem.cpp  ==========

#include "FrameWork\main.h"
#include "SwordAttackSystem.h"
#include "FlyingSword.h"
#include "SwordAnimationManager.h"
#include "SwordCollisionHandler.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\input.h"
#include "FrameWork\player.h"
#include "Combat\AttackSystem.h"
#include "Combat\FastCombatConfig.h" 
#include <cmath>

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Static Configuration Data Initialization
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

const SwordAttackSystem::ComboConfig SwordAttackSystem::s_BasicCombos[4] = {
    {"thrust1",         25,  0.3f,  false, 0.0f},
    {"uppercut_skill",  50,  0.8f,  false, 0.0f},
    {"sweep_skill",     80,  1.2f,  true,  4.0f},
    {"circle_skill",    100, 2.0f,  true,  5.0f},
};

const SwordAttackSystem::SkillConfig SwordAttackSystem::s_Skills[1] = {
    {"ultimate_skill", 150, 2.5f, true, 8.0f}
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

SwordAttackSystem::SwordAttackSystem(FlyingSword* sword)
    : m_Sword(sword), m_AttackSystem(nullptr)
{
    m_CurrentMode = AttackMode::BASIC_COMBAT;

    m_ComboCount = 0;
    m_ComboTimer = 0.0f;
    m_ComboCooldown = 1.0f;
    m_IsAttackCompletionLocked = false;
    m_CompletionLockProgress = 0.75f;

    m_PlayerPosition = Vector3::Zero();
    m_PlayerRotation = Vector3::Zero();

    m_CurrentAttackDamage = 0;
    m_CurrentAttackName = "idle";

    m_AttackDurations[0] = 0.3f;
    m_AttackDurations[1] = 0.35f;
    m_AttackDurations[2] = 0.5f;
    m_AttackDurations[3] = 0.8f;
    m_AttackDurations[4] = 2.0f;

    m_BarrageState.isActive = false;
    m_BarrageState.strikeCount = 0;
    m_BarrageState.timer = 0.0f;
    m_BarrageState.nextStrikeTime = 0.0f;
    m_BarrageState.interval = 0.08f;
    m_BarrageState.maxStrikes = 30;
    m_BarrageState.startPos = Vector3::Zero();
    m_BarrageState.direction = Vector3::Zero();

    // 攻击计时器初始化
    m_AttackActiveTimer = 0.0f;
    m_AttackActiveDuration = 0.0f;

    InitializeAttackConfigs();
}

SwordAttackSystem::~SwordAttackSystem() {
    printf("[SwordAttack] SwordAttackSystem destroyed\n");
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Main Update Logic
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAttackSystem::Update(float deltaTime) {
    // Update combo timer
    if (m_ComboTimer > 0.0f) {
        m_ComboTimer -= deltaTime;
        if (m_ComboTimer <= 0.0f) {
            ResetCombo();
        }
    }

    // Update barrage attack state
    if (m_BarrageState.isActive) {
        UpdateBarrageAttack();
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 使用计时器来管理碰撞体的激活时长
    // 这比检查 SwordState 和动画进度更可靠，不会有时序问题
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_Sword && m_AttackActiveTimer > 0.0f) {
        m_AttackActiveTimer -= deltaTime;

        if (m_AttackActiveTimer <= 0.0f) {
            m_AttackActiveTimer = 0.0f;

            // 时间到，关闭碰撞体
            SwordCollisionHandler* collisionHandler = m_Sword->GetCollisionHandler();
            if (collisionHandler && collisionHandler->IsColliderActive()) {
                collisionHandler->DeactivateCollider();
                printf("[SwordAttack] [FIX] Collider auto-deactivated after %.2fs\n",
                    m_AttackActiveDuration);
            }
        }
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Attack Trigger (Basic Combo)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

bool SwordAttackSystem::TriggerAttack() {
    if (!CanAttack() || !m_Sword) return false;

    m_CurrentMode = AttackMode::BASIC_COMBAT;
    m_IsAttackCompletionLocked = false;

    int currentAttackIndex = m_ComboCount;

    ExecuteAttackByCombo();

    m_ComboCount++;

    if (m_ComboCount >= 4) {
        m_ComboCount = 0;
        m_ComboTimer = 0.0f;
    }
    else {
        m_ComboTimer = m_ComboCooldown;
    }

    float attackDuration = m_AttackDurations[currentAttackIndex];
    NotifyAttackStart(attackDuration, "flying_sword");

    return true;
}

bool SwordAttackSystem::CanAttack() const {
    if (!m_Sword) return false;

    SwordState currentState = m_Sword->GetSwordState();
    bool validState = (currentState == SwordState::Following ||
        currentState == SwordState::Combo);

    if (!validState) {
        return false;
    }

    if (m_IsAttackCompletionLocked) {
        return false;
    }

    SwordAnimationManager* animManager = m_Sword->GetAnimationManager();
    if (animManager && animManager->IsAnimating()) {
        float animProgress = animManager->GetAnimationProgress();
        return animProgress >= 0.5f;
    }

    return true;
}

void SwordAttackSystem::StopAttack() {
    m_CurrentAttackDamage = 0;
    m_CurrentAttackName = "idle";
    m_IsAttackCompletionLocked = false;

    // 清除计时器
    m_AttackActiveTimer = 0.0f;
    m_AttackActiveDuration = 0.0f;

    if (m_Sword) {
        SwordCollisionHandler* collisionHandler = m_Sword->GetCollisionHandler();
        if (collisionHandler) {
            collisionHandler->DeactivateCollider();
            printf("[SwordAttack] Collider deactivated on StopAttack\n");
        }
    }

    ResetBarrageAttack();
}

void SwordAttackSystem::ResetCombo() {
    m_ComboCount = 0;
    m_ComboTimer = 0.0f;
    m_IsAttackCompletionLocked = false;
    ResetBarrageAttack();

    //  combo重置时也确保碰撞体关闭
    m_AttackActiveTimer = 0.0f;
    m_AttackActiveDuration = 0.0f;

    if (m_Sword) {
        SwordCollisionHandler* collisionHandler = m_Sword->GetCollisionHandler();
        if (collisionHandler && collisionHandler->IsColliderActive()) {
            collisionHandler->DeactivateCollider();
            printf("[SwordAttack] [FIX] Collider deactivated on combo reset\n");
        }
    }

    printf("[SwordAttack] Combo reset\n");
}

bool SwordAttackSystem::IsAttacking() const {
    if (!m_Sword) return false;
    return m_Sword->GetSwordState() != SwordState::Following;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Attack Type Queries
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

SwordAttackType SwordAttackSystem::GetCurrentAttackType() const {
    int currentAttackIndex = (m_ComboCount - 1 + 4) % 4;

    switch (currentAttackIndex) {
    case 0: return SwordAttackType::Thrust;
    case 1: return SwordAttackType::Uppercut;
    case 2: return SwordAttackType::Sweep;
    case 3: return SwordAttackType::CircleSweep;
    }
}

std::string SwordAttackSystem::GetCurrentAttackName() const {
    return m_CurrentAttackName;
}

void SwordAttackSystem::SetPlayerTransform(const Vector3& position, const Vector3& rotation) {
    m_PlayerPosition = position;
    m_PlayerRotation = rotation;
}

void SwordAttackSystem::UpdateCompletionLock(float progress, int attackIndex) {
    bool needsCompletionLock = ShouldApplyCompletionLock(attackIndex, progress);

    if (needsCompletionLock && !m_IsAttackCompletionLocked) {
        m_IsAttackCompletionLocked = true;
    }
}

void SwordAttackSystem::UpdateBarrageAttack() {
    if (!m_BarrageState.isActive) return;

    float deltaTime = Manager::GetDeltaTime();
    m_BarrageState.timer += deltaTime;

    if (m_BarrageState.timer >= m_BarrageState.nextStrikeTime &&
        m_BarrageState.strikeCount < m_BarrageState.maxStrikes) {
        ExecuteBarrageStrike();
        ScheduleNextBarrageStrike();
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Private Method Implementations
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAttackSystem::ExecuteAttackByCombo() {
    int currentAttackIndex = (m_ComboCount) % 4;
    SetupAttackConfig(currentAttackIndex);

    if (!m_Sword) return;

    Vector3 attackDirection = GetAttackDirection();
    Vector3 attackPoint = GetAttackPoint();

    SwordAnimationManager* animManager = m_Sword->GetAnimationManager();
    if (animManager) {
        SwordAnimationType animType;

        switch (currentAttackIndex) {
        case 0:
            animType = SwordAnimationType::Thrust;
            break;
        case 1:
            animType = SwordAnimationType::Uppercut;
            break;
        case 2:
            animType = SwordAnimationType::Sweep;
            break;
        case 3:
            animType = SwordAnimationType::CircleSweep;
            break;
        default:
            animType = SwordAnimationType::Thrust;
            break;
        }

        animManager->SetPlayerTransform(m_PlayerPosition, m_PlayerRotation);
        animManager->StartAnimation(animType, currentAttackIndex);
    }

    // Activate collision detection
    SwordCollisionHandler* collisionHandler = m_Sword->GetCollisionHandler();
    if (collisionHandler) {
        collisionHandler->ActivateColliderForAttack(m_CurrentAttackName, m_CurrentAttackDamage);

        // 启动碰撞体自动关闭计时器
        // 碰撞体只在攻击持续时间内激活，到时间自动关闭
        float colliderDuration = m_AttackDurations[currentAttackIndex];
        m_AttackActiveDuration = colliderDuration;
        m_AttackActiveTimer = colliderDuration;

        printf("[SwordAttack] Collider will auto-deactivate in %.2fs\n", colliderDuration);
    }
}

void SwordAttackSystem::SetupAttackConfig(int comboIndex) {
    if (comboIndex < 0 || comboIndex >= 4) return;

    const AttackConfig& config = m_AttackConfigs[comboIndex];
    m_CurrentAttackName = config.name;
    m_CurrentAttackDamage = config.damage;

    if (config.setupFunction) {
        config.setupFunction(this);
    }
}

void SwordAttackSystem::NotifyAttackStart(float duration, const std::string& weaponType) {
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (player) {
        player->NotifyWeaponAttackStart(duration, weaponType);
    }
}

void SwordAttackSystem::NotifyAttackEnd() {
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (player) {
        player->NotifyWeaponAttackEnd();
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Attack Type Setup Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAttackSystem::SetupThrustAttack(int comboIndex) {
}

void SwordAttackSystem::SetupUppercutAttack() {
}

void SwordAttackSystem::SetupSweepAttack() {
}

void SwordAttackSystem::SetupCircleSweepAttack() {
}

void SwordAttackSystem::SetupBarrageAttack() {
    InitializeBarrageAttack();

    if (m_Sword) {
        SwordAnimationManager* animManager = m_Sword->GetAnimationManager();
        if (animManager) {
            animManager->SetPlayerTransform(m_PlayerPosition, m_PlayerRotation);
            animManager->StartAnimation(SwordAnimationType::Barrage, 5);
            printf("[SwordAttack] Flying sword Barrage animation started\n");
        }
        else {
            printf("[SwordAttack] ERROR: SwordAnimationManager is NULL\n");
        }
    }
}

void SwordAttackSystem::InitializeBarrageAttack() {
    m_BarrageState.isActive = true;
    m_BarrageState.strikeCount = 0;
    m_BarrageState.timer = 0.0f;
    m_BarrageState.nextStrikeTime = 0.3f;

    Vector3 playerForward = GetAttackDirection();
    m_BarrageState.startPos = m_PlayerPosition + playerForward * 2.5f;
    m_BarrageState.startPos.y = m_PlayerPosition.y + 1.0f;
    m_BarrageState.direction = playerForward;
}

void SwordAttackSystem::ExecuteBarrageStrike() {
    m_BarrageState.strikeCount++;

    if (m_AttackSystem) {
        bool isEarlyStrike = m_BarrageState.strikeCount <= 10;
        bool isMidStrike = m_BarrageState.strikeCount > 10 && m_BarrageState.strikeCount <= 20;
        bool isLateStrike = m_BarrageState.strikeCount > 20;

        Vector3 strikePos = m_BarrageState.startPos;
        float spreadRange = isEarlyStrike ? 1.0f : (isMidStrike ? 1.5f : 2.0f);
        float randomX = ((float)rand() / RAND_MAX - 0.5f) * spreadRange;
        float randomZ = ((float)rand() / RAND_MAX - 0.5f) * spreadRange;
        strikePos.x += randomX;
        strikePos.z += randomZ;

        AttackSystem::AttackConfig barrageConfig;
        barrageConfig.name = "barrage_strike";
        barrageConfig.colliderType = ColliderType::BOX;
        barrageConfig.size = Vector3(0.8f, 0.8f, 1.2f);
        barrageConfig.damage = isLateStrike ? 20 : 15;
        barrageConfig.duration = 0.08f;
        barrageConfig.offset = Vector3(0, 0, 0);

        m_AttackSystem->TriggerAttack(barrageConfig, strikePos, m_BarrageState.direction);
    }
}

void SwordAttackSystem::ScheduleNextBarrageStrike() {
    float baseInterval = m_BarrageState.interval;
    float randomVariation = ((float)rand() / RAND_MAX - 0.5f) * 0.02f;
    float accelerationFactor = 1.0f - (m_BarrageState.strikeCount * 0.01f);
    accelerationFactor = fmaxf(accelerationFactor, 0.5f);

    float finalInterval = baseInterval * accelerationFactor + randomVariation;
    m_BarrageState.nextStrikeTime = m_BarrageState.timer + finalInterval;
}

void SwordAttackSystem::ResetBarrageAttack() {
    m_BarrageState.isActive = false;
    m_BarrageState.strikeCount = 0;
    m_BarrageState.timer = 0.0f;
    m_BarrageState.nextStrikeTime = 0.0f;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Helper Method Implementations
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

Vector3 SwordAttackSystem::GetAttackDirection() const {
    return Vector3(
        sinf(m_PlayerRotation.y),
        0.0f,
        cosf(m_PlayerRotation.y)
    );
}

Vector3 SwordAttackSystem::GetAttackPoint() const {
    Vector3 playerForward = GetAttackDirection();
    Vector3 attackPoint = m_PlayerPosition + playerForward * 2.5f;
    attackPoint.y = m_PlayerPosition.y + 0.5f;
    return attackPoint;
}

bool SwordAttackSystem::ShouldApplyCompletionLock(int attackIndex, float progress) const {
    if (attackIndex < 3) {
        return false;
    }

    switch (attackIndex) {
    case 3:
        return progress >= 0.8f;
    case 4:
        return progress >= 0.75f;
    case 5:
        return progress >= 0.95f;
    default:
        return false;
    }
}

void SwordAttackSystem::InitializeAttackConfigs() {
    m_AttackConfigs[0] = {
        "thrust1",
        25,
        m_AttackDurations[0],
        [](SwordAttackSystem* system) { system->SetupThrustAttack(0); }
    };

    m_AttackConfigs[1] = {
        "uppercut_skill",
        50,
        m_AttackDurations[1],
        [](SwordAttackSystem* system) { system->SetupUppercutAttack(); }
    };

    m_AttackConfigs[2] = {
        "sweep_skill",
        80,
        m_AttackDurations[2],
        [](SwordAttackSystem* system) { system->SetupSweepAttack(); }
    };

    m_AttackConfigs[3] = {
        "circle_skill",
        100,
        m_AttackDurations[3],
        [](SwordAttackSystem* system) { system->SetupCircleSweepAttack(); }
    };
}