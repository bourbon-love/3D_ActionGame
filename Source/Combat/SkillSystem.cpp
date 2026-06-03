// ========== SkillSystem.cpp ==========
#include "SkillSystem.h"
#include "FastCombatConfig.h"
#include "Framework\player.h"
#include "Sword\FlyingSword.h"
#include "Sword\SwordAttackSystem.h"
#include "Animation\AnimationModel.h"
#include "Framework\input.h"
#include "Framework\manager.h"
#include <stdio.h>
#include "Combat\PlayerCombatHandler.h"

using namespace FastCombat;


SkillSystem::SkillSystem(PLAYER* player, FlyingSword* sword)
    : m_Player(player), m_FlyingSword(sword), m_PlayerAnimModel(nullptr)
{
    InitializeSkillData();
}

SkillSystem::~SkillSystem() {
    printf("SkillSystem destroyed\n");
}

void SkillSystem::Initialize() {
    printf("\n=== SkillSystem Initialized ===\n");
    PrintSkillStatus();
}

void SkillSystem::InitializeSkillData() {
    // 从配置初始化4个技能
    for (int i = 0; i < 1; i++) {
        const Skill& config = SKILLS[i];

        m_Skills[i].name = config.name;
        m_Skills[i].keyBinding = config.keyBinding[0]; // "E" -> 'E'
        m_Skills[i].cooldown = config.cooldown;
        m_Skills[i].currentCD = 0.0f;
        m_Skills[i].duration = config.duration;
        m_Skills[i].damage = static_cast<int>(config.damage);
        m_Skills[i].isActive = false;
        m_Skills[i].activeTimer = 0.0f;

        m_Skills[i].playerAnim = config.playerAnim;
        m_Skills[i].swordAnim = config.swordAnim;

    }
}

void SkillSystem::Update(float deltaTime) {
    UpdateSkillCooldowns(deltaTime);
    UpdateActiveSkill(deltaTime);
}

void SkillSystem::UpdateSkillCooldowns(float deltaTime) {
    for (int i = 0; i < 1; i++) {
        if (m_Skills[i].currentCD > 0.0f) {
            m_Skills[i].currentCD -= deltaTime;
            if (m_Skills[i].currentCD < 0.0f) {
                m_Skills[i].currentCD = 0.0f;
            }
        }
    }
}

void SkillSystem::UpdateActiveSkill(float deltaTime) {
    for (int i = 0; i < 1; i++) {
        if (m_Skills[i].isActive) {
            m_Skills[i].activeTimer += deltaTime;

            // 检查技能是否完成
            if (m_Skills[i].activeTimer >= m_Skills[i].duration) {
                CompleteSkill(static_cast<SkillSlot>(i));
            }
        }
    }
}

bool SkillSystem::TryCastSkill(SkillSlot slot) {
    int index = GetSkillIndex(slot);

    if (!IsSkillReady(slot)) {
        printf(" Skill %s not ready (CD: %.1fs)\n",
            m_Skills[index].name.c_str(),
            m_Skills[index].currentCD);
        return false;
    }

    // 取消正在施放的技能
    if (IsAnyCasting()) {
        CancelCurrentSkill();
    }

    return CastSkill(slot);
}

bool SkillSystem::CastSkill(SkillSlot slot) {
    int index = GetSkillIndex(slot);
    SkillData& skill = m_Skills[index];

    printf("\n Casting Skill: %s\n", skill.name.c_str());

    // 标记技能激活
    skill.isActive = true;
    skill.activeTimer = 0.0f;
    skill.currentCD = skill.cooldown;

    if (m_Player) {
        PlayerCombatHandler* combatHandler = m_Player->GetCombatHandler();
        if (combatHandler) {
            combatHandler->PlaySkillAnimation(skill.playerAnim, skill.duration);
            printf("    Player animation '%s' started\n", skill.playerAnim.c_str());
        }
    }


    if (m_FlyingSword) {
        printf(" DEBUG: FlyingSword exists\n");

        SwordAttackSystem* attackSystem = m_FlyingSword->GetAttackSystem();
        if (attackSystem) {
            attackSystem->SetupBarrageAttack();

        }
        else {
            printf(" DEBUG: AttackSystem is NULL\n");
        }
    }
    else {
        printf(" DEBUG: FlyingSword is NULL\n");
    }

    if (m_OnSkillCast) {
        m_OnSkillCast(slot);
    }

    return true;
}
void SkillSystem::CompleteSkill(SkillSlot slot) {
    int index = GetSkillIndex(slot);
    SkillData& skill = m_Skills[index];

    printf(" Skill %s completed\n", skill.name.c_str());

    skill.isActive = false;
    skill.activeTimer = 0.0f;

    // 回调通知
    if (m_OnSkillComplete) {
        m_OnSkillComplete(slot);
    }
}

void SkillSystem::CancelCurrentSkill() {
    for (int i = 0; i < 1; i++) {
        if (m_Skills[i].isActive) {
            printf(" Cancelled skill: %s\n", m_Skills[i].name.c_str());
            m_Skills[i].isActive = false;
            m_Skills[i].activeTimer = 0.0f;
        }
    }
}

bool SkillSystem::IsSkillReady(SkillSlot slot) const {
    int index = GetSkillIndex(slot);
    return m_Skills[index].IsReady();
}

bool SkillSystem::IsAnyCasting() const {
    for (int i = 0; i < 1; i++) {
        if (m_Skills[i].isActive) {
            return true;
        }
    }
    return false;
}

float SkillSystem::GetSkillCD(SkillSlot slot) const {
    int index = GetSkillIndex(slot);
    return m_Skills[index].currentCD;
}

float SkillSystem::GetSkillCDPercent(SkillSlot slot) const {
    int index = GetSkillIndex(slot);
    return m_Skills[index].GetCDPercent();
}

void SkillSystem::ResetAllCooldowns() {
    for (int i = 0; i < 1; i++) {
        m_Skills[i].currentCD = 0.0f;
    }
    printf(" All cooldowns reset\n");
}

void SkillSystem::PrintSkillStatus() const {

    for (int i = 0; i < 1; i++) {
        const SkillData& skill = m_Skills[i];
        printf("[%c] %-20s ", skill.keyBinding, skill.name.c_str());

        if (skill.isActive) {
            printf(" CASTING (%.1fs/%.1fs)\n",
                skill.activeTimer, skill.duration);
        }
        else if (skill.currentCD > 0.0f) {
            printf(" CD: %.1fs/%.1fs (%.0f%%)\n",
                skill.currentCD, skill.cooldown,
                skill.GetCDPercent() * 100);
        }
        else {
            printf(" READY\n");
        }
    }
    printf("\n");
}

int SkillSystem::GetSkillIndex(SkillSlot slot) const {
    return static_cast<int>(slot);
}