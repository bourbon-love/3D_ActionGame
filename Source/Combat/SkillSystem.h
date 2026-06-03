// ========== SkillSystem.h ==========
#pragma once
#include "FrameWork\gameObject.h"
#include <functional>
#include <string>


// 前向声明
class PLAYER;
class FlyingSword;
class AnimationModel;

// 技能槽位
enum class SkillSlot {
    ULTIMATE       // F
};

// 技能状态
struct SkillData {
    std::string name;
    char keyBinding;           // 按键
    float cooldown;            // 总冷却时间
    float currentCD;           // 当前冷却
    float duration;            // 技能持续时间
    int damage;
    bool isActive;             // 是否正在施放
    float activeTimer;         // 施放计时器
    
    // 动画配置
    std::string playerAnim;
    std::string swordAnim;

    bool IsReady() const { return currentCD <= 0.0f && !isActive; }
    float GetCDPercent() const { return currentCD / cooldown; }
};

class SkillSystem {
private:
    PLAYER* m_Player;
    FlyingSword* m_FlyingSword;
    AnimationModel* m_PlayerAnimModel;

    // 技能槽位
    SkillData m_Skills[1];

    // 回调函数
    std::function<void(SkillSlot)> m_OnSkillCast;
    std::function<void(SkillSlot)> m_OnSkillComplete;

public:
    SkillSystem(PLAYER* player, FlyingSword* sword);
    ~SkillSystem();

    void Initialize();
    void Update(float deltaTime);

    // === 技能触发接口 ===
    bool TryCastSkill(SkillSlot slot);
    void CancelCurrentSkill();

    // === 状态查询 ===
    bool IsSkillReady(SkillSlot slot) const;
    bool IsAnyCasting() const;
    float GetSkillCD(SkillSlot slot) const;
    float GetSkillCDPercent(SkillSlot slot) const;

    // === 配置接口 ===
    void SetPlayerAnimModel(AnimationModel* model) { m_PlayerAnimModel = model; }
    void SetOnSkillCast(std::function<void(SkillSlot)> callback) { m_OnSkillCast = callback; }
    void SetOnSkillComplete(std::function<void(SkillSlot)> callback) { m_OnSkillComplete = callback; }

    // === 调试接口 ===
    void ResetAllCooldowns();
    void PrintSkillStatus() const;

private:
    void InitializeSkillData();
    void UpdateSkillCooldowns(float deltaTime);
    void UpdateActiveSkill(float deltaTime);
    bool CastSkill(SkillSlot slot);
    void CompleteSkill(SkillSlot slot);
    int GetSkillIndex(SkillSlot slot) const;
};