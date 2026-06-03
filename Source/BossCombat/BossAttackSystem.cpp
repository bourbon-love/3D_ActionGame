// BossAttackSystem.cpp
#include "BossAttackSystem.h"
#include "Enemy/BossEnemy.h"
#include "Framework/manager.h"
#include <iostream>
#include "JumpSlamAttack.h"

BossAttackSystem::BossAttackSystem(Boss* boss)
    : m_Boss(boss)
    , m_CurrentAttack(nullptr)
    , m_IsInCombo(false)
    , m_CurrentComboStep(0)
    , m_CurrentComboName("")
{
    printf("[BossAttackSystem] Initialized\n");
}

BossAttackSystem::~BossAttackSystem() {
    m_CurrentAttack.reset();
    m_AttackLibrary.clear();
    printf("[BossAttackSystem] Destroyed\n");
}

void BossAttackSystem::Update(float deltaTime) {
    if (m_CurrentAttack) {
        m_CurrentAttack->Update(deltaTime);

        if (m_CurrentAttack->IsComplete()) {
            if (m_IsInCombo) {
                const AttackConfig* config = m_CurrentAttack->GetConfig();

                if (config && config->isCombo &&
                    m_CurrentComboStep < config->comboChain.size() - 1) {

                    // 继续下一段
                    m_CurrentComboStep++;
                    std::string nextAttackName = config->comboChain[m_CurrentComboStep];

                    printf("[BossAttackSystem] Combo step %d: %s\n",
                        m_CurrentComboStep + 1, nextAttackName.c_str());

                    ExecuteAttack(nextAttackName);
                    return;  // 这里直接返回，不清理
                }
                else {
                    //连击完成，但要延迟清理
                    printf("[BossAttackSystem] Combo complete!\n");
                    // 不在这里立即 ResetCombo()
                }
            }

            //统一清理（连击和普通攻击）
            m_CurrentAttack.reset();

            //只有在这里才重置连击状态
            if (m_IsInCombo) {
                ResetCombo();
            }
        }
    }
}

void BossAttackSystem::RegisterAttack(const std::string& name, const AttackConfig& config) {
    m_AttackLibrary[name] = config;

}



bool BossAttackSystem::ExecuteAttack(const std::string& attackName) {
    // 检查是否可以攻击
    if (m_CurrentAttack && !m_IsInCombo) {
        printf("[BossAttackSystem] Already attacking, cannot start new attack\n");
        return false;
    }
    printf("\n[ExecuteAttack] Called with: %s\n", attackName.c_str());
    printf("  IsInCombo: %s\n", m_IsInCombo ? "TRUE" : "FALSE");
    printf("  ComboStep: %d\n", m_CurrentComboStep);

    // 查找攻击配置
    auto it = m_AttackLibrary.find(attackName);
    if (it == m_AttackLibrary.end()) {
        printf("[BossAttackSystem] Attack '%s' not found in library\n", attackName.c_str());
        return false;
    }

    const AttackConfig& config = it->second;

    printf("  Found config:\n");
    printf("    Animation: %s\n", config.animationName.c_str());
    printf("    IsCombo: %s\n", config.isCombo ? "TRUE" : "FALSE");
    printf("    RecoveryDuration: %.2f\n", config.recoveryDuration);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 跳跃类攻击（单次或连击）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (attackName == "JumpSlam" || attackName.find("Jump") != std::string::npos) {
        JumpSlamAttack* jumpAttack = new JumpSlamAttack(m_Boss, config);

        //传入连击信息
        if (config.isCombo) {
            // 判断是否是最后一跳
            bool isLastJump = (m_CurrentComboStep == config.comboChain.size() - 1);

            //传入连击信息
            jumpAttack->SetComboInfo(
                true,                    // isPartOfCombo
                isLastJump,              // isLastInCombo
                m_CurrentComboStep       // comboIndex (0-based)
            );

            //悬停时间递减
            if (m_CurrentComboStep > 0) {
                float baseHoverTime = 2.0f;
                float decrement = 0.5f;
                float minHoverTime = 0.5f;
                float hoverTime = baseHoverTime - (m_CurrentComboStep * decrement);
                hoverTime = std::max(hoverTime, minHoverTime);

                jumpAttack->SetHoverDuration(hoverTime);
            }
        }
        else {
            // 单次跳跃攻击
            printf("[BossAttackSystem] Single jump attack\n");
            jumpAttack->SetComboInfo(false, true, 0);  // 不是连击，但算"最后一跳"
        }

        m_CurrentAttack = std::unique_ptr<BossAttackPattern>(jumpAttack);
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 普通攻击
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    else {
        m_CurrentAttack = std::make_unique<BossAttackPattern>(m_Boss, config);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 如果是连击的第一段，初始化连击状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (config.isCombo && !m_IsInCombo) {
        m_IsInCombo = true;
        m_CurrentComboStep = 0;
        m_CurrentComboName = attackName;
    }

    return true;
}
void BossAttackSystem::CancelCurrentAttack() {
    if (m_CurrentAttack) {
        m_CurrentAttack->Cancel();
        m_CurrentAttack.reset();
        ResetCombo();
        printf("[BossAttackSystem] Current attack cancelled\n");
    }
}

void BossAttackSystem::ResetCombo() {
    m_IsInCombo = false;
    m_CurrentComboStep = 0;
    m_CurrentComboName = "";
}