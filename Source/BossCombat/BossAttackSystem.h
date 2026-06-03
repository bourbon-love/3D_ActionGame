#pragma once
#include <vector>
#include <memory>
#include <map>
#include "BossAttackPattern.h"


class JumpSlamAttack;
class Boss;

class BossAttackSystem {
private:
    Boss* m_Boss;
    std::unique_ptr<BossAttackPattern> m_CurrentAttack;
    std::map<std::string, AttackConfig> m_AttackLibrary;  // 攻击库

    bool m_IsInCombo;              // 是否在连击中
	bool m_IsInComboPause;         // 是否在连击间隔中
    int m_CurrentComboStep;        // 当前连击第几段（0开始）
    std::string m_CurrentComboName; // 当前连击名称
public:
    BossAttackSystem(Boss* boss);
    ~BossAttackSystem();

    void Update(float deltaTime);

    // 注册攻击模式
    void RegisterAttack(const std::string& name, const AttackConfig& config);
    //void RegisterJumpSlamAttack(const std::string& name, const AttackConfig& config);
    // 执行攻击
    bool ExecuteAttack(const std::string& attackName);

    // 状态查询
    bool IsAttacking() const { return m_CurrentAttack != nullptr; }
    bool CanAttack() const { return m_CurrentAttack == nullptr; }
    BossAttackPattern* GetCurrentAttack() { return m_CurrentAttack.get(); }
    const BossAttackPattern* GetCurrentAttack() const { return m_CurrentAttack.get(); }
    // 取消当前攻击
    void CancelCurrentAttack();

    bool IsInCombo() const { return m_IsInCombo; }
    int GetCurrentComboStep() const { return m_CurrentComboStep; }
    void ResetCombo();
    bool IsInComboPause() const { return m_IsInComboPause; }
};