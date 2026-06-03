// ========== PlayerCombatHandler.cpp ==========
// Combat handler for player - manages attacks, skills, animations, and audio
#include "Combat\PlayerCombatHandler.h"
#include "FrameWork\player.h"
#include "Sword\FlyingSword.h"
#include "SkillSystem.h"
#include "FrameWork\InputBufferSystem.h"
#include "Animation\CombatAnimationManager.h"
#include "Sword\SwordAttackSystem.h"
#include "AttackSystem.h"
#include "Animation\AnimationModel.h"
#include "Enemy\Enemy.h"
#include "Collision\Collider.h"
#include "FrameWork\Particle.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\input.h"
#include <stdio.h>
#include <algorithm>
#include "FrameWork\audio.h"
#include "FrameWork\bullet.h"
#include "DefenseSystem.h"
#include "Sword/SwordCollisionHandler.h"
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

PlayerCombatHandler::PlayerCombatHandler(PLAYER* player)
    : m_Player(player)
    , m_FlyingSword(nullptr)
    , m_SkillSystem(nullptr)
    , m_InputBuffer(nullptr)
    , m_CombatAnimManager(nullptr)
    , m_AttackSystem(nullptr)
    , m_IsInCombat(false)
    , m_CombatExitTimer(0.0f)
    , m_IsWeaponAttacking(false)
    , m_CurrentAttackDuration(0.0f)
    , m_CurrentWeaponType("sword")
    , m_CurrentAnimationState(PlayerAnimationState::IDLE)
    , m_PreviousAnimationState(PlayerAnimationState::IDLE)
    , m_AttackAnimationTimer(0.0f)
    , m_AttackAnimationDuration(0.0f)
    , m_CurrentAttackAnimation("")
    , m_IsAttackAnimationPlaying(false)
    , m_AttackAnimationFrame(0)
    , m_IsPlayingSkill(false)
    , m_CurrentSkillAnim("")
    , m_SkillAnimTimer(0.0f)
    , m_SkillAnimDuration(0.0f)
    , m_CurrentAttackHit(false)
    , m_SwingSound(nullptr)
    , m_ShootSound(nullptr)
    , m_HitSound(nullptr)
    , m_SkillSound(nullptr)
    , m_DefenseSystem(nullptr)
{
}

PlayerCombatHandler::~PlayerCombatHandler() {
    // Cleanup combat components

    if (m_DefenseSystem) {
        delete m_DefenseSystem;
        m_DefenseSystem = nullptr;
    }
    if (m_InputBuffer) {
        delete m_InputBuffer;
        m_InputBuffer = nullptr;
    }

    if (m_SkillSystem) {
        delete m_SkillSystem;
        m_SkillSystem = nullptr;
    }

    if (m_CombatAnimManager) {
        delete m_CombatAnimManager;
        m_CombatAnimManager = nullptr;
    }

    // Cleanup audio resources
    if (m_SwingSound) {
        m_SwingSound->Uninit();
        delete m_SwingSound;
        m_SwingSound = nullptr;
    }

    if (m_ShootSound) {
        m_ShootSound->Uninit();
        delete m_ShootSound;
        m_ShootSound = nullptr;
    }

    if (m_HitSound) {
        m_HitSound->Uninit();
        delete m_HitSound;
        m_HitSound = nullptr;
    }

    if (m_SkillSound) {
        m_SkillSound->Uninit();
        delete m_SkillSound;
        m_SkillSound = nullptr;
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Initialization
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::Initialize(FlyingSword* sword, SkillSystem* skills,
    InputBufferSystem* buffer, CombatAnimationManager* animManager, AttackSystem* attackSystem) {
    // Setup core combat systems
    m_FlyingSword = sword;
    m_SkillSystem = skills;
    m_InputBuffer = buffer;
    m_CombatAnimManager = animManager;
    m_AttackSystem = attackSystem;
    m_DefenseSystem = new DefenseSystem(m_Player, m_FlyingSword);
    // Load combat audio
    m_SwingSound = new Audio();
    m_SwingSound->Load("asset\\audio\\SwordBGM.wav");

    m_ShootSound = new Audio();
    m_ShootSound->Load("asset\\audio\\ShootBGM.wav");

    m_HitSound = new Audio();
    m_HitSound->Load("asset\\audio\\HitBGM.wav");

    m_SkillSound = new Audio();
    m_SkillSound->Load("asset\\audio\\SkillBGM1.wav");
    
    // Configure input buffer system
    ConfigureInputBuffer(0.25f, 0.65f);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Update Loop
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::Update(float deltaTime) {
    // Update input buffer system
    if (m_InputBuffer) {
        m_InputBuffer->Update(deltaTime);
    }

    // Update skill system
    if (m_SkillSystem) {
        m_SkillSystem->Update(deltaTime);
    }

    if (m_DefenseSystem) {
        m_DefenseSystem->Update(deltaTime);
    }

    // Update skill animation timer
    if (m_IsPlayingSkill) {
        m_SkillAnimTimer += deltaTime;

        // Check if skill animation completed
        if (m_SkillAnimTimer >= m_SkillAnimDuration) {
            printf("[Combat] Skill animation '%s' completed\n", m_CurrentSkillAnim.c_str());

            // Reset skill animation state
            m_IsPlayingSkill = false;
            m_CurrentSkillAnim = "";
            m_SkillAnimTimer = 0.0f;
            m_SkillAnimDuration = 0.0f;
            m_IsAttackAnimationPlaying = false;
            m_AttackAnimationTimer = 0.0f;
            m_CurrentAttackAnimation = "";
        }
    }

    // Update combat animation synchronization
    if (m_CombatAnimManager && m_CombatAnimManager->IsAnimationActive()) {
        m_CombatAnimManager->UpdateSynchronization(deltaTime);

        if (m_IsAttackAnimationPlaying) {
            m_AttackAnimationTimer += deltaTime;

            if (ShouldEndAttackAnimation()) {
                EndAttackAnimation();
            }
        }
    }

    // Update combat state timer
    UpdateCombatState(deltaTime);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Input Handling
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::HandleCombatInput() {
    if (!m_FlyingSword) return;

    ProcessDefenseInput();

    // Priority 1: Check skill input (highest priority)
    ProcessSkillInput();

    ProcessShootAttack();
    // Priority 2: Check basic attack (left mouse button)
    if (Input::GetMouseTrigger(0)) {
        ProcessBasicAttack();
    }
}



void PlayerCombatHandler::ProcessShootAttack() {
    // Handle right mouse button shoot attack
    if (Input::GetMouseTrigger(2)) {
        // Check energy cost
        if (!m_Player->HasEnergy(PLAYER::ENERGY_COST_SHOOT)) {
            return;
        }

        // Consume energy and fire bullet
        if (m_Player->ConsumeEnergy(PLAYER::ENERGY_COST_SHOOT)) {
            // Play shoot sound effect
            if (m_ShootSound) {
                m_ShootSound->Play(false);
            }

            // Fire bullet toward mouse cursor
            m_Player->FireBulletTowardsMouse(BulletType::Normal);
        }
    }
}

void PlayerCombatHandler::ProcessSkillInput() {
    if (!m_SkillSystem) return;

    // F key - Ultimate skill (Wan Jian Qi Fa / Ten Thousand Swords)
    if (Input::GetKeyTrigger('F')) {
        // Check energy requirement
        if (!m_Player->HasEnergy(PLAYER::ENERGY_COST_ULTIMATE)) {
            return;
        }

        // Try to cast skill
        if (m_SkillSystem->TryCastSkill(SkillSlot::ULTIMATE)) {
            // Consume energy and play skill sound
            if (m_Player->ConsumeEnergy(PLAYER::ENERGY_COST_ULTIMATE)) {
                if (m_SkillSound) {
                    m_SkillSound->Play(false);
                }
                EnterCombat();
            }
        }
    }
}

void PlayerCombatHandler::ProcessDefenseInput() {
    if (!m_DefenseSystem) {
        static int warnCount = 0;
        if (++warnCount == 1) {
            printf("[Combat] WARNING: DefenseSystem is null\n");
        }
        return;
    }

    // 右键按下 - 开始防御
    if (Input::GetMouseTrigger(1)) {
        printf("[Combat] Right mouse pressed, attempting defense...\n");

        if (m_DefenseSystem->StartDefense()) {
            printf("[Combat] Defense started successfully\n");
        }
        else {
            printf("[Combat] Defense failed to start\n");

            // ⭐ 添加详细调试信息
            if (m_Player) {
                printf("  Player attacking: %s\n",
                    m_Player->IsAnyWeaponAttacking() ? "YES" : "NO");
                printf("  Player energy: %.1f\n",
                    m_Player->GetCurrentEnergy());
            }

        }
    }
    // 右键松开 - 结束防御
    else if (Input::GetMouseRelease(1)) {
        if (m_DefenseSystem->IsDefending()) {
            m_DefenseSystem->EndDefense();
            printf("[Combat] Defense ended by release\n");
        }
    }
}
void PlayerCombatHandler::ProcessBasicAttack() {
    // Validate flying sword state
    if (!m_FlyingSword) {
        return;
    }

    if (m_FlyingSword->GetDestroy()) {
        return;
    }
    if (m_DefenseSystem && m_DefenseSystem->IsDefending()) {
        m_DefenseSystem->EndDefense();
    }
    // Check energy requirement
    if (!m_Player->HasEnergy(PLAYER::ENERGY_COST_ATTACK)) {
        return;
    }

    // Process input through buffer system
    if (m_InputBuffer) {
        InputResult result = m_InputBuffer->ProcessInput();

        switch (result) {
        case InputResult::EXECUTED:
            // Attack successfully executed
            if (m_Player->ConsumeEnergy(PLAYER::ENERGY_COST_ATTACK)) {

                if (m_FlyingSword && m_FlyingSword->IsInDefenseMode()) {
                    m_FlyingSword->SetDefenseMode(false);
                    printf("[Combat]Forced disable sword defense mode\n");
                }
                // Play swing sound (miss sound, will be overridden if hit detected)
                if (m_SwingSound) {
                    m_SwingSound->Play(false);
                }

                // Reset hit detection flag
                m_CurrentAttackHit = false;

                // Start attack timer
                m_InputBuffer->StartAttack(0.8f);
                EnterCombat();
            }
            break;

        case InputResult::BUFFERED:
            printf("[Combat] Attack BUFFERED\n");
            break;

        case InputResult::REJECTED:
            printf("[Combat] Attack REJECTED\n");
            break;
        }
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Combat State Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::UpdateCombatState(float deltaTime) {
    if (m_IsInCombat) {
        // If not attacking, start exit timer
        if (!IsAttacking()) {
            m_CombatExitTimer += deltaTime;

            // Exit combat after delay
            if (m_CombatExitTimer >= COMBAT_EXIT_DELAY) {
                ExitCombat();
            }
        }
        else {
            // Reset exit timer while attacking
            m_CombatExitTimer = 0.0f;
        }
    }
}

void PlayerCombatHandler::EnterCombat() {
    if (!m_IsInCombat) {
        m_IsInCombat = true;
        printf("[Combat] Entered combat\n");
    }
    m_CombatExitTimer = 0.0f;
}

void PlayerCombatHandler::ExitCombat() {
    m_IsInCombat = false;
    m_CombatExitTimer = 0.0f;
    printf("[Combat] Exited combat\n");
}

bool PlayerCombatHandler::IsAttacking() const {
    // Check if flying sword is attacking
    if (m_FlyingSword && m_FlyingSword->IsAttacking()) {
        return true;
    }

    // Skill animation counts as attacking
    if (m_IsPlayingSkill) {
        return true;
    }

    // Check if skill system is casting
    if (m_SkillSystem && m_SkillSystem->IsAnyCasting()) {
        return true;
    }

    // Check animation manager state
    if (m_CombatAnimManager && m_CombatAnimManager->IsAnimationActive()) {
        return true;
    }

    return false;
}

bool PlayerCombatHandler::TryCancelWithDash() {
    if (!IsAttacking()) return false;

    // Check if attack can be cancelled
    if (m_CombatAnimManager) {
        float progress = m_CombatAnimManager->GetCurrentProgress();

        // Allow dash cancel after 70% animation progress
        if (progress >= 0.7f) {
            // Cancel current attack
            if (m_FlyingSword) {
                SwordAttackSystem* attackSystem = m_FlyingSword->GetAttackSystem();
                if (attackSystem) {
                    attackSystem->StopAttack();
                }
            }

            if (m_SkillSystem) {
                m_SkillSystem->CancelCurrentSkill();
            }

            if (m_CombatAnimManager) {
                m_CombatAnimManager->EndCurrentAnimation();
            }

            printf("[Combat] Attack cancelled by Dash\n");
            return true;
        }
    }

    return false;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Input Buffer Configuration
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::ConfigureInputBuffer(float bufferWindow, float inputThreshold) {
    if (!m_InputBuffer) return;

    // Set buffer timing parameters
    m_InputBuffer->SetBufferWindow(bufferWindow);
    m_InputBuffer->SetInputThreshold(inputThreshold);

    // Set callback for executing attacks
    m_InputBuffer->SetExecuteCallback([this]() {
        this->ExecuteCurrentWeaponAttack();
        });

    // Set callback for checking attack availability
    m_InputBuffer->SetCanAttackCallback([this]() {
        return this->CanCurrentWeaponAttack();
        });
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Weapon Attack Notifications
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::NotifyWeaponAttackStart(float duration, const std::string& weaponType) {
    // Update weapon state
    m_IsWeaponAttacking = true;
    m_CurrentAttackDuration = duration;
    m_CurrentWeaponType = weaponType;
    m_CurrentAttackHit = false;  // Reset hit detection flag

    // Notify input buffer system
    if (m_InputBuffer) {
        m_InputBuffer->StartAttack(duration);
    }

    // Get combo index and trigger corresponding player animation
    if (m_FlyingSword) {
        SwordAttackSystem* attackSystem = m_FlyingSword->GetAttackSystem();
        if (attackSystem) {
            int comboIndex = attackSystem->GetComboCount() - 1;
            if (comboIndex < 0) comboIndex = 3;
            comboIndex = std::max(0, std::min(comboIndex, 3));
            TriggerPlayerCombatAnimation(comboIndex);
        }
    }
}

void PlayerCombatHandler::NotifyWeaponAttackEnd() {
    if (m_FlyingSword) {
        SwordCollisionHandler* collisionHandler = m_FlyingSword->GetCollisionHandler();
        if (collisionHandler) {
            if (collisionHandler->IsColliderActive()) {
                printf("[Combat] Collider still active after attack - forcing deactivate!\n");
                collisionHandler->DeactivateCollider();
            }
        }
    }

    // Play swing sound only if attack missed
    if (!m_CurrentAttackHit) {
        if (m_SwingSound) {
            m_SwingSound->Play(false);
        }
    }

    if (m_IsWeaponAttacking) {
        EndAttackAnimation();
    }

    m_IsWeaponAttacking = false;
    m_CurrentAttackDuration = 0.0f;
    m_CurrentAttackHit = false;

    if (m_InputBuffer) {
        m_InputBuffer->EndAttack();
    }

    printf("[Combat] Weapon attack ended\n");
}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Attack Execution
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

float PlayerCombatHandler::GetAttackProgress() const {
    if (!m_InputBuffer) {
        return m_IsWeaponAttacking ? 0.5f : 1.0f;
    }
    return m_InputBuffer->GetAttackProgress();
}

void PlayerCombatHandler::ExecuteCurrentWeaponAttack() {
    if (!m_FlyingSword) return;

    // Get current combo index
    SwordAttackSystem* attackSystem = m_FlyingSword->GetAttackSystem();
    if (attackSystem) {
        int comboIndex = attackSystem->GetComboCount();
        TriggerPlayerCombatAnimation(comboIndex);
    }

    // Trigger flying sword attack
    m_FlyingSword->TriggerAttack();
}

bool PlayerCombatHandler::CanCurrentWeaponAttack() const {
    if (!m_FlyingSword) return false;
    return m_FlyingSword->CanAttack();
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Hit Detection & Effects
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::HandleWeaponHit(GameObject* target, int damage, const std::string& attackName) {
    Enemy* enemy = nullptr;

    // Try to convert target directly to enemy
    enemy = dynamic_cast<Enemy*>(target);
    if (!enemy) {
        // If not enemy, try to get parent object from collider
        Collider* collider = dynamic_cast<Collider*>(target);
        if (collider) {
            GameObject* parent = collider->GetParentObject();
            if (parent) {
                enemy = dynamic_cast<Enemy*>(parent);
            }
        }
    }

    if (enemy) {
        // Mark attack as hit (prevents swing sound from playing)
        m_CurrentAttackHit = true;

        // Play hit sound effect
        if (m_HitSound) {
            m_HitSound->Play(false);
        }

        // Apply damage to enemy
        enemy->TakeDamage(damage);

        // Trigger visual hit effects
        TriggerHitEffects(enemy->GetPosition(), attackName);

        printf("[Combat] Hit enemy for %d damage with %s\n", damage, attackName.c_str());
    }
}

void PlayerCombatHandler::TriggerHitEffects(Vector3 hitPosition, const std::string& attackName) {
    // Create particle effect at hit position
    Particle* hitEffect = Manager::GetScene()->AddGameObject<Particle>(2);
    if (hitEffect) {
        // Offset particle spawn position slightly above hit point
        Vector3 effectPos = hitPosition;
        effectPos.y += 1.2f;

        // Select burst color based on attack type
        XMFLOAT4 burstColor;

        if (attackName == "thrust1") {
            burstColor = XMFLOAT4(1.0f, 1.0f, 0.9f, 1.0f);  // Platinum white
        }
        else if (attackName == "uppercut_skill") {
            burstColor = XMFLOAT4(0.9f, 1.0f, 1.0f, 1.0f);  // Cool white
        }
        else if (attackName == "sweep_skill") {
            burstColor = XMFLOAT4(1.0f, 0.6f, 0.2f, 1.0f);  // Orange-red
        }
        else if (attackName == "circle_skill") {
            burstColor = XMFLOAT4(0.8f, 0.4f, 1.0f, 1.0f);  // Purple
        }
        else if (attackName == "barrage_strike") {
            burstColor = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);  // Pure white
        }
        else {
            burstColor = XMFLOAT4(1.0f, 1.0f, 0.0f, 1.0f);  // Default yellow
        }

        // Trigger particle burst effect
        hitEffect->TriggerImpactBurst(effectPos, burstColor);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Animation Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PlayerCombatHandler::TriggerPlayerCombatAnimation(int comboIndex) {
    if (m_CombatAnimManager) {
        m_CombatAnimManager->StartCombatAnimation(comboIndex);
    }
}

void PlayerCombatHandler::StartAttackAnimation(const std::string& animationName, float duration) {
    m_CurrentAttackAnimation = animationName;
    m_AttackAnimationDuration = duration;
    m_AttackAnimationTimer = 0.0f;
    m_IsAttackAnimationPlaying = true;

    UpdateAnimationState(PlayerAnimationState::ATTACKING);
}

void PlayerCombatHandler::EndAttackAnimation() {
    m_IsAttackAnimationPlaying = false;
    m_AttackAnimationTimer = 0.0f;
    m_CurrentAttackAnimation = "";

    UpdateAnimationState(PlayerAnimationState::IDLE);
}

std::string PlayerCombatHandler::GetCurrentCombatAnimation() const {
    // Return skill animation if playing skill
    if (m_IsPlayingSkill) {
        return m_CurrentSkillAnim;
    }

    // Check animation manager validity
    if (!m_CombatAnimManager) {
        return "Idle";
    }

    // Check if combat animation is active
    if (!m_CombatAnimManager->IsAnimationActive()) {
        return "Idle";
    }

    // Get current combo index
    int comboIndex = m_CombatAnimManager->GetCurrentComboIndex();

    // Return corresponding animation name
    return GetCombatAnimationName(comboIndex);
}

bool PlayerCombatHandler::ShouldEndAttackAnimation() const {
    float minAnimationTime = GetMinimumAnimationTime(m_CurrentAttackAnimation);
    if (m_AttackAnimationTimer >= minAnimationTime) {
        return true;
    }
    return false;
}

void PlayerCombatHandler::UpdateAnimationState(PlayerAnimationState newState, const Vector3& moveDirection) {
    if (!m_Player) return;

    // Don't allow state change during combat animation
    if (m_IsAttackAnimationPlaying && newState != PlayerAnimationState::ATTACKING) {
        return;
    }

    // Update animation state
    m_PreviousAnimationState = m_CurrentAnimationState;
    m_CurrentAnimationState = newState;

    // Get animation model
    AnimationModel* animModel = m_Player->GetAnimationModel();
    if (!animModel) return;

    std::string animationName;
    unsigned int frame = 0;  // Use default frame

    // Determine animation based on state
    switch (m_CurrentAnimationState) {
    case PlayerAnimationState::IDLE:
        animationName = "Idle";
        break;

    case PlayerAnimationState::MOVING:
        // Movement animation handled by Player's CalculateMovementAnimation
        return;

    case PlayerAnimationState::ATTACKING:
    {
        animationName = m_CurrentAttackAnimation;
        frame = static_cast<unsigned int>(m_AttackAnimationFrame);
        float speedMultiplier = GetAnimationSpeedMultiplier(animationName);
        frame = static_cast<unsigned int>(frame * speedMultiplier);
        break;
    }

    case PlayerAnimationState::DASHING:
        animationName = "Run";
        break;
    }

    // Update animation model
    if (!animationName.empty()) {
        animModel->Update(animationName.c_str(), frame);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Animation Helper Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

std::string PlayerCombatHandler::GetCombatAnimationName(int comboIndex) const {
    switch (comboIndex) {
    case 0: return "combat2";  // 1st combo hit
    case 1: return "combat3";  // 2nd combo hit
    case 2: return "combat4";  // 3rd combo hit
    case 3: return "combat5";  // 4th combo hit (finisher)
    default: return "combat2";
    }
}

float PlayerCombatHandler::GetAttackDuration(int comboIndex) const {
    // Duration for each combo stage (in seconds)
    const float durations[] = { 0.3f, 0.35f, 0.5f, 0.8f, 2.5f };
    if (comboIndex >= 0 && comboIndex < 5) {
        return durations[comboIndex];
    }
    return 0.3f;
}

float PlayerCombatHandler::GetMinimumAnimationTime(const std::string& animationName) const {
    // Minimum time before animation can be cancelled (in seconds)
    if (animationName == "combat2") return 0.3f;
    if (animationName == "combat3") return 0.35f;
    if (animationName == "combat4") return 0.5f;
    if (animationName == "combat5") return 0.8f;
    if (animationName == "combat6") return 2.0f;
    return 0.3f;
}

float PlayerCombatHandler::GetAnimationLength(const std::string& animationName) const {
    // Total animation length (in seconds)
    if (animationName == "combat2") return 0.8f;
    if (animationName == "combat3") return 1.3f;
    if (animationName == "combat4") return 3.17f;
    if (animationName == "combat5") return 3.17f;
    if (animationName == "combat6") return 3.0f;
    return 1.0f;
}

float PlayerCombatHandler::GetAnimationSpeedMultiplier(const std::string& animationName) const {
    // Speed multiplier for each animation
    if (animationName == "combat2") return 2.5f;
    if (animationName == "combat3") return 2.0f;
    if (animationName == "combat4") return 1.8f;
    if (animationName == "combat5") return 1.5f;
    if (animationName == "combat6") return 1.0f;
    return 2.0f;
}

float PlayerCombatHandler::GetAnimationProgress() const {
    // Return skill animation progress if playing skill
    if (m_IsPlayingSkill) {
        if (m_SkillAnimDuration <= 0.0f) return 1.0f;
        return m_SkillAnimTimer / m_SkillAnimDuration;
    }

    // Check if animation manager is valid
    if (!m_CombatAnimManager) {
        return 1.0f;  // No manager, consider complete
    }

    // Check if combat animation is active
    if (!m_CombatAnimManager->IsAnimationActive()) {
        return 1.0f;  // No active animation, consider complete
    }

    // Return current animation progress
    return m_CombatAnimManager->GetCurrentProgress();
}

void PlayerCombatHandler::PlaySkillAnimation(const std::string& animName, float duration) {
    if (!m_Player) {
        printf("[Combat] Cannot play skill animation: invalid player\n");
        return;
    }

    printf("[Combat] Playing skill animation: %s (%.2fs)\n", animName.c_str(), duration);

    // Mark as playing skill animation
    m_IsPlayingSkill = true;
    m_CurrentSkillAnim = animName;
    m_SkillAnimTimer = 0.0f;
    m_SkillAnimDuration = duration;
}

int PlayerCombatHandler::GetCurrentComboIndex() const {
    // Skills are not part of combo chain
    if (m_IsPlayingSkill) {
        return -1;
    }

    // Check animation manager validity
    if (!m_CombatAnimManager) {
        return 0;
    }

    // Return current combo index
    return m_CombatAnimManager->GetCurrentComboIndex();
}