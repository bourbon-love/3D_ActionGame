// ========== DefenseSystem.cpp ==========
#include "DefenseSystem.h"
#include "FrameWork\player.h"
#include "Sword\FlyingSword.h"
#include "FrameWork\audio.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\Particle.h"
#include "Sword/SwordAttackSystem.h"
#include <stdio.h>

DefenseSystem::DefenseSystem(PLAYER* player, FlyingSword* sword)
    : m_Player(player)
    , m_Sword(sword)
    , m_CurrentState(DefenseState::None)
    , m_StateTimer(0.0f)
	, m_HasBlockedThisFrame(false)
{
    if (m_Sword) {
        m_TrueSwordScale = m_Sword->GetScale();
        m_OriginalSwordScale = m_TrueSwordScale;  // 初始化为真实值
        printf("[DefenseSystem] Saved true sword scale: (%.2f, %.2f, %.2f)\n",
            m_TrueSwordScale.x, m_TrueSwordScale.y, m_TrueSwordScale.z);
    }
    else {
        m_TrueSwordScale = Vector3(1.0f, 1.0f, 1.0f);
        m_OriginalSwordScale = m_TrueSwordScale;
    }

    //// 加载音效
 

    m_PerfectBlockSound = new Audio();
    m_PerfectBlockSound->Load("asset\\audio\\parry.wav");
	m_PerfectBlockSound->SetVolume(0.3f);

    //m_DefenseBreakSound = new Audio();
    //m_DefenseBreakSound->Load("asset\\audio\\DefenseBreak.wav");
}

DefenseSystem::~DefenseSystem() {
    if (m_PerfectBlockSound) {
        m_PerfectBlockSound->Uninit();
        delete m_PerfectBlockSound;
    }
    if (m_DefenseBreakSound) {
        m_DefenseBreakSound->Uninit();
        delete m_DefenseBreakSound;
    }
}

void DefenseSystem::Update(float deltaTime) {
    // 重置格挡标志
    m_HasBlockedThisFrame = false;

    if (m_CurrentState == DefenseState::None) {
        if (m_Sword && m_Sword->IsInDefenseMode()) {
            printf("[Defense] WARNING: State is None but sword is in defense mode - fixing!\n");
            m_Sword->SetDefenseMode(false);
        }
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 如果不在防御状态,直接返回
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CurrentState == DefenseState::None) {
        return;
    }

    // ⭐⭐⭐ 调试:打印当前状态 ⭐⭐⭐
    static int frameCount = 0;
    frameCount++;
    if (frameCount % 60 == 0) {  // 每60帧打印一次
        const char* stateNames[] = { "None", "Preparing", "PerfectWindow", "NormalDefense", "Recovery" };
        printf("[DefenseSystem] Frame %d, State: %s, Timer: %.2f\n",
            frameCount, stateNames[(int)m_CurrentState], m_StateTimer);

        if (m_Player) {
            printf("[DefenseSystem] Player Energy: %.2f/%.2f\n",
                m_Player->GetCurrentEnergy(), m_Player->GetMaxEnergy());
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新计时器
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_StateTimer += deltaTime;

    if (m_CurrentState != DefenseState::Recovery) {
        float energyCost = DEFENSE_ENERGY_DRAIN_RATE * deltaTime;

        // ⭐ 调试:每帧打印消耗
        static float totalConsumed = 0.0f;
        totalConsumed += energyCost;

        if (m_Player) {
            m_Player->ConsumeEnergy(energyCost);

            // 检查精力是否耗尽
            if (m_Player->GetCurrentEnergy() <= 0.0f) {
                PlayDefenseBreakSound();
                EndDefense();
                return;
            }
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 状态机
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    switch (m_CurrentState) {
    case DefenseState::Preparing:
        UpdatePreparing(deltaTime);
        break;

    case DefenseState::PerfectWindow:
        UpdatePerfectWindow(deltaTime);
        break;

    case DefenseState::NormalDefense:
        UpdateNormalDefense(deltaTime);
        break;

    case DefenseState::Recovery:
        UpdateRecovery(deltaTime);
        break;
    }
}


bool DefenseSystem::StartDefense() {

	// 检查玩家和飞剑是否存在
    if (!m_Player || !m_Sword) {
        printf("[Defense] Failed: Player or Sword is null\n");
        return false;
    }
    // 检查是否已经在防御
    if (m_CurrentState != DefenseState::None) {
        return false;
    }

    // 检查精力
    if (!m_Player->HasEnergy(10.0f)) {
        return false;
    }


    //强制停止所有攻击
    FlyingSword* sword = m_Sword;  
    if (sword && !sword->GetDestroy()) {
        // 获取攻击系统
        SwordAttackSystem* attackSystem = sword->GetAttackSystem();
        if (attackSystem) {
            attackSystem->StopAttack();
            printf("[Defense] Stopped sword attack\n");
        }

        // 强制回到Following状态
        if (sword->GetSwordState() != SwordState::Following) {
            sword->RecallSword();
            printf("[Defense] Recalled sword to Following\n");
        }
    }

    if (m_Sword) {
        m_Sword->SetDefenseMode(true);
        printf("[Defense] Sword defense mode ENABLED\n");
    }

    // 保存原始状态
    m_OriginalSwordPosition = m_Sword->GetPosition();
    m_OriginalSwordScale = m_TrueSwordScale;
    // 播放音效
    PlayDefenseStartSound();

    // 进入准备阶段
    TransitionToState(DefenseState::Preparing);

    return true;
}
void DefenseSystem::EndDefense() {
    if (m_CurrentState == DefenseState::None) {
        return;
    }

    printf("[Defense] Ending defense\n");

    //直接进入None状态，不要经过Recovery
    if (m_Sword) {
		m_Sword->SetScale(m_TrueSwordScale);
        m_Sword->SetDefenseMode(false);
        printf("[Defense] Sword defense mode DISABLED\n");
    }

    //立即重置状态
    m_CurrentState = DefenseState::None;
    m_StateTimer = 0.0f;
    m_HasBlockedThisFrame = false;

    printf("[Defense] Defense state FULLY RESET\n");
}

DefenseResult DefenseSystem::OnAttackReceived(int damage) {
    if (!m_Player || damage <= 0) {
        return DefenseResult::None;
    }

    if (m_HasBlockedThisFrame) {
        return DefenseResult::None;
    }
    m_HasBlockedThisFrame = true;

    switch (m_CurrentState) {
    case DefenseState::PerfectWindow:
    {
        printf("[Defense] PERFECT BLOCK!\n");
        PlayPerfectBlockEffect();
        return DefenseResult::Perfect;
    }
    case DefenseState::NormalDefense:
    {
        printf("[Defense] Normal block\n");

        int reducedDamage = (int)(damage * NORMAL_DEFENSE_REDUCTION);
        printf("[Defense] Normal block (damage: %d -> %d)\n",
            damage, reducedDamage);
        m_Player->TakeDamage(reducedDamage);
        m_Player->ConsumeEnergy(BLOCK_ENERGY_COST);

        PlayNormalBlockEffect();

        if (m_Player->GetCurrentEnergy() <= 0) {
            printf("[Defense] Broken!\n");
            EndDefense();
            return DefenseResult::Broken;
        }

        return DefenseResult::Normal;
    }

    default:
        return DefenseResult::None;
    }
}

float DefenseSystem::GetDefenseProgress() const {
    switch (m_CurrentState) {
    case DefenseState::Preparing:
        return m_StateTimer / PREPARE_TIME;
    case DefenseState::PerfectWindow:
        return m_StateTimer / PERFECT_WINDOW;
    case DefenseState::Recovery:
        return m_StateTimer / RECOVERY_TIME;
    default:
        return 0.0f;
    }
}

void DefenseSystem::ForceReset()
{
        printf("[DefenseSystem] FORCE RESET called\n");

        m_CurrentState = DefenseState::None;
        m_StateTimer = 0.0f;
        m_HasBlockedThisFrame = false;

        if (m_Sword) {
            m_Sword->SetDefenseMode(false);
        }

        printf("[DefenseSystem]Force reset complete\n");
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 状态更新
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void DefenseSystem::UpdatePreparing(float deltaTime) {
    // 移动飞剑到防御位置
    MoveSwordToDefensePosition();

    if (m_StateTimer >= PREPARE_TIME) {
        TransitionToState(DefenseState::PerfectWindow);
    }
}

void DefenseSystem::UpdatePerfectWindow(float deltaTime) {
    // 保持完美防御姿态
    MoveSwordToDefensePosition();
    ScaleSwordForPerfect();

    if (m_StateTimer >= PERFECT_WINDOW) {
        TransitionToState(DefenseState::NormalDefense);
    }
}

void DefenseSystem::UpdateNormalDefense(float deltaTime) {

    MoveSwordToDefensePosition();
    // 缩小到正常防御
    ScaleSwordToNormal();

   
}

void DefenseSystem::UpdateRecovery(float deltaTime) {
    // 飞剑返回跟随位置
    ReturnSwordToFollow();

    if (m_StateTimer >= RECOVERY_TIME) {
        if (m_Sword) {
		    m_Sword->SetScale(m_TrueSwordScale);
            m_Sword->SetDefenseMode(false);
            printf("[Defense] Sword defense mode DISABLED\n");
        }
        TransitionToState(DefenseState::None);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 状态转换
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void DefenseSystem::TransitionToState(DefenseState newState) {
    m_CurrentState = newState;
    m_StateTimer = 0.0f;

    const char* stateNames[] = { "None", "Preparing", "PerfectWindow", "NormalDefense", "Recovery" };
    printf("[Defense] State: %s\n", stateNames[(int)newState]);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 飞剑控制
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void DefenseSystem::MoveSwordToDefensePosition() {
    if (!m_Player || !m_Sword) return;

    // 计算玩家前方位置
    Vector3 playerPos = m_Player->GetPosition();
    Vector3 playerForward = m_Player->GetForward();

    m_DefensePosition = playerPos + playerForward * 2.0f;  // 前方2米
    m_DefensePosition.y = playerPos.y + 1.5f;  // 胸口高度

    float moveSpeed = 0.3f;  // 默认快速移动

    switch (m_CurrentState) {
    case DefenseState::Preparing:
        // 准备阶段: 快速移动到位置
        moveSpeed = 0.3f;
        break;

    case DefenseState::PerfectWindow:
    case DefenseState::NormalDefense:
        // 防御阶段: 紧密跟随玩家
        moveSpeed = 0.5f;  // 更快的跟随速度
        break;

    default:
        break;
    }

    // 平滑移动
    Vector3 currentPos = m_Sword->GetPosition();
    Vector3 newPos =lerp(currentPos, m_DefensePosition, moveSpeed);

    Vector3 targetRotation = Vector3(0.0f, m_Player->GetRotation().y, 0.0f);

    m_Sword->SetDefenseTransform(newPos, targetRotation);
}

void DefenseSystem::ScaleSwordForPerfect() {
    if (!m_Sword) return;

    // 放大到1.5倍
    Vector3 targetScale = m_TrueSwordScale * PERFECT_SCALE;

    float t = m_StateTimer / PERFECT_WINDOW;
    Vector3 currentScale = m_Sword->GetScale();
    Vector3 newScale = lerp(currentScale, targetScale, t);

    m_Sword->SetScale(newScale);
}

void DefenseSystem::ScaleSwordToNormal() {
    if (!m_Sword) return;

    // 恢复到正常大小
    Vector3 targetScale = m_TrueSwordScale * NORMAL_SCALE;

    Vector3 currentScale = m_Sword->GetScale();
    Vector3 newScale = lerp(currentScale, targetScale, 0.2f);

    m_Sword->SetScale(newScale);
}

void DefenseSystem::ReturnSwordToFollow() {
    if (!m_Sword) return;

    // 恢复原始大小
    float t = m_StateTimer / RECOVERY_TIME;
    Vector3 currentScale = m_Sword->GetScale();
    Vector3 newScale = lerp(currentScale, m_TrueSwordScale, t);
    m_Sword->SetScale(newScale);

}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 特效和音效
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void DefenseSystem::PlayPerfectBlockEffect() {
    if (!m_PerfectBlockSound) return;

    m_PerfectBlockSound->Play(false);

    // 创建金色闪光特效
    Vector3 effectPos = m_DefensePosition;
    Particle* effect = Manager::GetScene()->AddGameObject<Particle>(2);
    if (effect) {
        effect->TriggerImpactBurst(effectPos, XMFLOAT4(1.0f, 0.9f, 0.3f, 1.0f));  // 金色
    }
}

void DefenseSystem::PlayNormalBlockEffect() {


    // 创建蓝色火花特效
    Vector3 effectPos = m_DefensePosition;
    Particle* effect = Manager::GetScene()->AddGameObject<Particle>(2);
    if (effect) {
        effect->TriggerImpactBurst(effectPos, XMFLOAT4(0.3f, 0.6f, 1.0f, 1.0f));  // 蓝色
    }
}

void DefenseSystem::PlayDefenseStartSound() {
}

void DefenseSystem::PlayDefenseBreakSound() {
    if (m_DefenseBreakSound) {
        m_DefenseBreakSound->Play(false);
    }
}