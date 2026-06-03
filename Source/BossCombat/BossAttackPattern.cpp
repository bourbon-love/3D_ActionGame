#include "BossAttackPattern.h"
#include "Enemy/BossEnemy.h"
#include "AttackWarning.h"
#include "Collision/SphereCollider.h"
#include "Framework/manager.h"
#include "Scene/scene.h"
#include "Framework/player.h"
#include "CircleWarning.h"
#include "ConeWarning.h"
#include "Animation/AnimationModel.h"
#include <Collision/ArcCollider.h>
#include <Combat/DefenseSystem.h>
#include "Combat/PlayerCombatHandler.h"
#include "Sword/FlyingSword.h"

Vector3 BossAttackPattern::CalculateHitboxPosition()
{
    Vector3 hitboxPosition = m_LockedPosition;
    hitboxPosition.y += 1.5f;
    return hitboxPosition;
}

BossAttackPattern::BossAttackPattern(Boss* boss, const AttackConfig& config)
    : m_Boss(boss)
    , m_Config(config)
    , m_CurrentPhase(AttackPhase::IDLE)
    , m_PhaseTimer(0.0f)
    , m_Warning(nullptr)
    , m_HitBox(nullptr)
    , m_HasHit(false)
    , m_CurrentFrame(0)     
    , m_FrameTimer(0.0f)
    , m_IsDirectionLocked(false)  
    , m_LockedRotationY(0.0f)
    , m_ComboIndex(0)              
    , m_ComboPauseTimer(0.0f)      
    , m_IsInComboPause(false)
    , m_IsJumpAttack(false)           
    , m_HasSavedJumpTarget(false)
    , m_JumpTargetPosition(Vector3::Zero())
{
    if (m_Config.animationName == "JumpAttack") {
        m_IsJumpAttack = true;
        printf("[BossAttack] This is a JUMP ATTACK!\n");
    }
}

BossAttackPattern::~BossAttackPattern() {
    if (m_Warning) {
        m_Warning->SetDestroy();
        m_Warning = nullptr;
    }
    if (m_HitBox) {
        m_HitBox->SetDestroy();
        m_HitBox = nullptr;
    }
}

void BossAttackPattern::Update(float deltaTime) {
    m_PhaseTimer += deltaTime;
    m_FrameTimer += deltaTime;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 连击间隔处理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsInComboPause) {
        m_ComboPauseTimer += deltaTime;

        if (m_ComboPauseTimer >= m_Config.comboPauseDuration) {
            // 连击间隔结束,开始下一段
            m_ComboIndex++;
            m_IsInComboPause = false;
            m_ComboPauseTimer = 0.0f;

            // 检查是否还有下一段
            if (m_Config.isCombo && m_ComboIndex < m_Config.comboChain.size()) {
                // 重置到Telegraph阶段开始下一段
                m_CurrentPhase = AttackPhase::TELEGRAPH;
                OnTelegraphStart();
                m_PhaseTimer = 0.0f;
                m_FrameTimer = 0.0f;
                m_CurrentFrame = 0;
                m_IsDirectionLocked = false;
                return;
            }
            else {
                // 连击结束
                m_CurrentPhase = AttackPhase::COMPLETE;
                OnComplete();
                return;
            }
        }
        return; // 间隔中不执行其他逻辑
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 获取当前段的动画名称
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    std::string currentAnimName = m_Config.animationName;
    if (m_Config.isCombo && m_ComboIndex < m_Config.comboChain.size()) {
        currentAnimName = m_Config.comboChain[m_ComboIndex];
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 动画帧计算
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float totalDuration = m_Config.telegraphDuration + m_Config.windupDuration +
        m_Config.activeDuration + m_Config.recoveryDuration;

    AnimationModel* animModel = m_Boss->GetAnimationModel();
    if (animModel) {
        int totalFrames = animModel->GetAnimationFrameCount(currentAnimName.c_str());
        if (totalFrames > 0) {
            float progress = m_FrameTimer / totalDuration;
            m_CurrentFrame = (int)(progress * totalFrames);
            if (m_CurrentFrame >= totalFrames) m_CurrentFrame = totalFrames - 1;
            if (m_CurrentFrame < 0) m_CurrentFrame = 0;
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段状态机
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    switch (m_CurrentPhase) {
    case AttackPhase::IDLE:
        m_CurrentPhase = AttackPhase::TELEGRAPH;
        OnTelegraphStart();
        m_PhaseTimer = 0.0f;
        m_FrameTimer = 0.0f;
        m_CurrentFrame = 0;
        m_IsDirectionLocked = false;

        break;

    case AttackPhase::TELEGRAPH:
    {
        if (m_IsJumpAttack && !m_HasSavedJumpTarget) {
            // 计算剩余时间
            float timeRemaining = m_Config.telegraphDuration - m_PhaseTimer;

            // ⭐ 调试: 每帧打印状态
            static int debugCounter = 0;
            if (++debugCounter % 30 == 0) {
                printf("[Jump Attack Debug] Timer: %.2f/%.2f, Remaining: %.2f\n",
                    m_PhaseTimer, m_Config.telegraphDuration, timeRemaining);
            }

            // 提前0.05秒保存目标位置
            if (timeRemaining <= 0.05f) {
                PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
                if (player) {
                    m_JumpTargetPosition = player->GetPosition();
                    m_HasSavedJumpTarget = true;

                    printf("\n");
                    printf("╔════════════════════════════════════════╗\n");
                    printf("║    ⭐ JUMP TARGET LOCKED! ⭐          ║\n");
                    printf("╚════════════════════════════════════════╝\n");
                    printf("  Target: (%.1f, %.1f, %.1f)\n",
                        m_JumpTargetPosition.x,
                        m_JumpTargetPosition.y,
                        m_JumpTargetPosition.z);
                    printf("  Saved at time: %.2f/%.2f\n",
                        m_PhaseTimer, m_Config.telegraphDuration);
                    printf("\n");
                }
                else {
                    printf("[Jump Attack] ERROR: Player is null!\n");
                }
            }
        }

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 更新警示位置
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        UpdateWarningPosition();

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 检查是否结束Telegraph阶段
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        if (m_PhaseTimer >= m_Config.telegraphDuration) {
            printf("[Attack] Telegraph phase complete, entering Windup\n");
            m_CurrentPhase = AttackPhase::WINDUP;
            OnWindupStart();
            m_PhaseTimer = 0.0f;
        }
        break;
    }
    case AttackPhase::WINDUP:
    {
        UpdateWarningPosition();

        if (m_PhaseTimer >= m_Config.windupDuration) {
            LockAttackDirection();
            m_CurrentPhase = AttackPhase::ACTIVE;
            OnActiveStart();
            m_PhaseTimer = 0.0f;
        }
        break;
    }
    case AttackPhase::ACTIVE:
    {
        if (m_IsJumpAttack && m_HasSavedJumpTarget && m_Boss) {
            m_Boss->SetPosition(m_JumpTargetPosition);
        }

        CheckHit();

        if (m_PhaseTimer >= m_Config.activeDuration) {
            m_CurrentPhase = AttackPhase::RECOVERY;
            OnRecoveryStart();
            m_PhaseTimer = 0.0f;
        }
        break;
    }
    case AttackPhase::RECOVERY:
    {
        if (m_IsJumpAttack && m_HasSavedJumpTarget && m_Boss) {
            m_Boss->SetPosition(m_JumpTargetPosition);

            // 调试输出
            static int lockCounter = 0;
            if (++lockCounter % 30 == 0) {
                printf("[Jump Attack] Recovery - position locked at (%.1f, %.1f, %.1f)\n",
                    m_JumpTargetPosition.x, m_JumpTargetPosition.y, m_JumpTargetPosition.z);
            }
        }

        if (m_PhaseTimer >= m_Config.recoveryDuration) {
            // 检查是否是连击
            if (m_Config.isCombo && m_ComboIndex < m_Config.comboChain.size() - 1) {
                // 还有下一段,进入连击间隔
                m_IsInComboPause = true;
                m_ComboPauseTimer = 0.0f;
            }
            else {
                // 单次攻击或连击最后一段
                m_CurrentPhase = AttackPhase::COMPLETE;
                OnComplete();
            }
        }
        break;
    }
    }
}
void BossAttackPattern::OnTelegraphStart() {
    printf("[Attack] Telegraph phase - Warning player!\n");

    if (m_IsJumpAttack) {
        m_HasSavedJumpTarget = false;
        m_JumpTargetPosition = Vector3::Zero();
        printf("[Jump Attack] Reset jump flags\n");
    }


    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    // 清理旧警示
    if (m_Warning) {
        if (!m_Warning->GetDestroy()) {
            m_Warning->SetDestroy();
        }
        m_Warning = nullptr;
    }

    // 创建警示
    switch (m_Config.warningShape) {
    case WarningShape::CIRCLE: {
        CircleWarning* circleWarning = Manager::GetScene()->AddGameObject<CircleWarning>(3);
        if (circleWarning) {
            circleWarning->SetPosition(player->GetPlayerPosition());
            circleWarning->SetRadius(m_Config.range);
            circleWarning->SetInnerRadius(m_Config.range * 0.3f);
            circleWarning->SetColor(m_Config.warningColor);
            circleWarning->SetDuration(m_Config.telegraphDuration);
            m_Warning = circleWarning;
        }
        break;
    }

    case WarningShape::CONE: {
        ConeWarning* coneWarning = Manager::GetScene()->AddGameObject<ConeWarning>(3);
        if (coneWarning) {
            coneWarning->SetPosition(m_Boss->GetPosition());
            coneWarning->SetRange(m_Config.range);
            coneWarning->SetAngle(m_Config.angle);

            float directionDegrees = m_Boss->GetRotation().y * (180.0f / XM_PI);

            while (directionDegrees < 0.0f) directionDegrees += 360.0f;
            while (directionDegrees >= 360.0f) directionDegrees -= 360.0f;

            coneWarning->SetDirection(directionDegrees);
            coneWarning->SetColor(m_Config.warningColor);
            coneWarning->SetDuration(m_Config.telegraphDuration);
            m_Warning = coneWarning;
        }
        break;
    }

    default:
        break;
    }
}
void BossAttackPattern::OnWindupStart() {

    // 隐藏警示
    if (m_Warning) {
        m_Warning->FadeOut();
        m_Warning = nullptr;
    }
}

void BossAttackPattern::OnActiveStart() {
    printf("\n╔════════════════════════════════════════╗\n");
    printf("║    ACTIVE PHASE - CREATING HITBOX      ║\n");
    printf("╚════════════════════════════════════════╝\n");

    m_HasHit = false;
    printf("  m_HasHit reset to FALSE\n");

    // ⭐⭐⭐ 调用虚函数获取碰撞体位置（子类可覆盖）
    Vector3 hitboxPosition = CalculateHitboxPosition();

    // 根据攻击类型创建碰撞体
    switch (m_Config.warningShape) {
    case WarningShape::CONE: {
        ArcCollider* arcHitbox = Manager::GetScene()->AddGameObject<ArcCollider>(1);
        if (arcHitbox) {
            arcHitbox->SetPosition(hitboxPosition);
            arcHitbox->SetRadius(m_Config.range);
            arcHitbox->SetAngle(m_Config.angle * (XM_PI / 180.0f));

            float adjustedRotation = m_LockedRotationY + XM_PI;
            Vector3 direction;
            direction.x = sinf(adjustedRotation);
            direction.y = 0.0f;
            direction.z = cosf(adjustedRotation);
            arcHitbox->SetDirection(direction);

            arcHitbox->SetCategory(ColliderCategory::DAMAGE);
            arcHitbox->SetTrigger(true);
            arcHitbox->SetParentObject(m_Boss);
            arcHitbox->AddCollisionCategory(ColliderCategory::PHYSICS);

            m_HitBox = arcHitbox;
            printf("  Created Arc hitbox at (%.1f, %.1f, %.1f)\n",
                hitboxPosition.x, hitboxPosition.y, hitboxPosition.z);
        }
        break;
    }

    case WarningShape::CIRCLE: {
        SphereCollider* sphereHitbox = Manager::GetScene()->AddGameObject<SphereCollider>(1);
        if (sphereHitbox) {
            sphereHitbox->SetPosition(hitboxPosition);
            sphereHitbox->SetRadius(m_Config.range);
            sphereHitbox->SetCategory(ColliderCategory::DAMAGE);
            sphereHitbox->SetTrigger(true);
            sphereHitbox->SetParentObject(m_Boss);
            sphereHitbox->AddCollisionCategory(ColliderCategory::PHYSICS);

            m_HitBox = sphereHitbox;
            printf("  Created Sphere hitbox at (%.1f, %.1f, %.1f) with radius %.1f\n",
                hitboxPosition.x, hitboxPosition.y, hitboxPosition.z, m_Config.range);
        }
        break;
    }

    default:
        printf("[Attack] ERROR: Unknown warning shape!\n");
        return;
    }
}
void BossAttackPattern::OnRecoveryStart() {
    printf("[Attack] Recovery phase - Boss vulnerable!\n");

    // 销毁攻击碰撞体
    if (m_HitBox) {
        m_HitBox->SetDestroy();
        m_HitBox = nullptr;
    }
}

void BossAttackPattern::OnComplete() {

    if (m_IsJumpAttack && m_Boss) {
        if (m_Boss->IsPositionLocked()) {
            m_Boss->UnlockPosition();
            printf("[Jump Attack] Attack COMPLETE - Position UNLOCKED!\n");
        }
    }
    // 清理
    if (m_Warning && !m_Warning->GetDestroy()) {
        m_Warning->SetDestroy();
    }
    m_Warning = nullptr;
}

void BossAttackPattern::CheckHit() {
    if (m_HasHit) return;  // 已经命中，防止重复

    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    Collider* playerCollider = player->GetBodyCollider();
    
    if (!playerCollider) {
        printf("[CheckHit] ERROR: Player has no body collider!\n");
        return;
    }


    CollisionData data;
    bool collided = m_HitBox->CheckCollision(playerCollider, data);

    //输出结果
    printf("  Collision Result: %s\n", collided ? "HIT!" : "MISS");

    if (collided) {
        OnHitPlayer();
        m_HasHit = true;
    }
    printf("\n");

}

void BossAttackPattern::OnHitPlayer() {
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    printf("\n╔════════════════════════════════════════╗\n");
    printf("║       BOSS ATTACK HIT PLAYER           ║\n");
    printf("╚════════════════════════════════════════╝\n");

    // ⭐⭐⭐ 详细调试输出
    PlayerCombatHandler* combatHandler = player->GetCombatHandler();
    DefenseSystem* defenseSystem = nullptr;

    printf("[Debug] CombatHandler: %p\n", combatHandler);

    if (combatHandler) {
        defenseSystem = combatHandler->GetDefenseSystem();
        printf("[Debug] DefenseSystem: %p\n", defenseSystem);

        if (defenseSystem) {
            printf("[Debug] Defense State: %d\n", (int)defenseSystem->GetCurrentState());
            printf("[Debug] IsDefending(): %s\n",
                defenseSystem->IsDefending() ? "TRUE" : "FALSE");
        }
    }

    // ⭐ 检查飞剑状态
    FlyingSword* sword = combatHandler->GetFlyingSword();
    if (sword) {
        printf("[Debug] Sword defense mode: %s\n",
            sword->IsInDefenseMode() ? "TRUE" : "FALSE");
        printf("[Debug] Sword state: %d\n", (int)sword->GetSwordState());
    }  

    if (combatHandler) {
        defenseSystem = combatHandler->GetDefenseSystem();
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 情况1: 玩家正在防御
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (defenseSystem && defenseSystem->IsDefending()) {
        printf("[Boss Attack] Player is DEFENDING\n");

        if (!m_Config.canBeParried) {
            printf("[Boss Attack] This attack CANNOT be parried (破防攻击)!\n");
            player->TakeDamage(m_Config.damage);
            defenseSystem->EndDefense();
            return;  
        }

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 可被格挡的攻击 - 交给DefenseSystem判断
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        printf("[Boss Attack] Can be parried, asking DefenseSystem...\n");

        DefenseResult result = defenseSystem->OnAttackReceived(m_Config.damage);

        printf("[Boss Attack] DefenseSystem returned: %d\n", (int)result);

        switch (result) {
        case DefenseResult::Perfect:
        {
            printf("     PERFECT PARRY!            ║\n");

            OnPlayerPerfectParry();
            return; 
        }

        case DefenseResult::Normal:
        {
            printf("[Boss Attack] Player normal block (50%% damage)\n");
            OnPlayerNormalBlock();
            return; 
        }

        case DefenseResult::Broken:
        {
            printf("[Boss Attack] Defense broken!\n");
            return; 
        }

        default:
        {
            printf("[Boss Attack] WARNING: Unknown defense result: %d\n", (int)result);
            break;
        }
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 情况2: 玩家未防御 - 正常受伤
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    printf("[Boss Attack] Player NOT defending - full damage!\n");
    player->TakeDamage(m_Config.damage);
}

void BossAttackPattern::OnPlayerPerfectParry() {
    printf("[Boss] >>> PARRIED! <<<\n");
    if (!m_Boss) return;
    
    m_Boss->OnParried(); 

}

void BossAttackPattern::OnPlayerNormalBlock() 
{
    printf("[Boss] Normal block - no special effect\n");
}

//  检查是否在完美防御窗口 
bool BossAttackPattern::IsInParryWindow() const {
    if (m_CurrentPhase != AttackPhase::ACTIVE) {
        return false;
    }

    if (!m_Config.canBeParried) {
        return false;
    }

    float activeProgress = m_PhaseTimer / m_Config.activeDuration;

    bool inWindow = (activeProgress >= m_Config.parryWindowStart &&
        activeProgress <= m_Config.parryWindowEnd);

    if (inWindow) {
        printf("[Boss Attack] IN PARRY WINDOW (%.1f%% - %.1f%%)\n",
            m_Config.parryWindowStart * 100.0f,
            m_Config.parryWindowEnd * 100.0f);
    }

    return inWindow;
}


void BossAttackPattern::Cancel() {
    m_CurrentPhase = AttackPhase::COMPLETE;
    OnComplete();
}

void BossAttackPattern::UpdateWarningPosition() {
    if (!m_Warning || m_Warning->GetDestroy()) {
        return;  
    }
    // 获取玩家位置
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    Vector3 bossPos = m_Boss->GetPosition();
    Vector3 playerPos = player->GetPosition();

    // 根据攻击类型更新警示位置
    if (m_Config.warningShape == WarningShape::CIRCLE) {
        // 圆形警示: 跟随Boss位置
        m_Warning->SetPosition(playerPos);
    }
    else if (m_Config.warningShape == WarningShape::CONE) {
        // 扇形警示: 跟随Boss朝向
        ConeWarning* coneWarning = dynamic_cast<ConeWarning*>(m_Warning);
        if (coneWarning) {
            // 计算朝向玩家的方向
            float bossRotationY = m_Boss->GetRotation().y;
            float directionDegrees = bossRotationY * (180.0f / XM_PI);
            directionDegrees -= 180.0f;

            while (directionDegrees < 0.0f) directionDegrees += 360.0f;
            while (directionDegrees >= 360.0f) directionDegrees -= 360.0f;

            coneWarning->SetDirection(directionDegrees);
            coneWarning->SetPosition(bossPos);
        }
    }
}

void BossAttackPattern::LockAttackDirection() {
    //  锁定当前的攻击方向和位置
    m_LockedPosition = m_Boss->GetPosition();
    m_LockedRotationY = m_Boss->GetRotation().y;
    m_IsDirectionLocked = true;

    

    Vector3 direction;
    direction.x = sinf(m_LockedRotationY);
    direction.y = 0.0f;
    direction.z = cosf(m_LockedRotationY);
  
}

