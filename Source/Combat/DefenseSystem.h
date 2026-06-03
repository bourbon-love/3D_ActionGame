// ========== DefenseSystem.h ==========
#pragma once
#include "FrameWork\main.h"
#include "FrameWork/Vector3.h"
// 防御状态
enum class DefenseState {
    None,              // 无防御
    Preparing,         // 准备阶段
    PerfectWindow,     // 完美防御窗口
    NormalDefense,     // 普通防御
    Recovery           // 恢复阶段
};

// 防御结果
enum class DefenseResult {
    None,              // 未防御
    Perfect,           // 完美格挡
    Normal,            // 普通防御
    Broken             // 防御被破
};

class DefenseSystem {
public:
    DefenseSystem(class PLAYER* player, class FlyingSword* sword);
    ~DefenseSystem();

    void Update(float deltaTime);

    // 防御控制
    bool StartDefense();           // 开始防御
    void EndDefense();             // 结束防御

    // 受击检测
    DefenseResult OnAttackReceived(int damage);

    // 状态查询
    bool IsDefending() const { return m_CurrentState != DefenseState::None; }
    bool IsInPerfectWindow() const { return m_CurrentState == DefenseState::PerfectWindow; }
    DefenseState GetCurrentState() const { return m_CurrentState; }
    float GetDefenseProgress() const;

    void ForceReset();

private:
    // 状态更新
    void UpdatePreparing(float deltaTime);
    void UpdatePerfectWindow(float deltaTime);
    void UpdateNormalDefense(float deltaTime);
    void UpdateRecovery(float deltaTime);

    // 状态转换
    void TransitionToState(DefenseState newState);

    // 飞剑控制
    void MoveSwordToDefensePosition();
    void ScaleSwordForPerfect();
    void ScaleSwordToNormal();
    void ReturnSwordToFollow();

    // 特效和音效
    void PlayPerfectBlockEffect();
    void PlayNormalBlockEffect();
    void PlayDefenseStartSound();
    void PlayDefenseBreakSound();

private:
    class PLAYER* m_Player;
    class FlyingSword* m_Sword;

    DefenseState m_CurrentState;
    float m_StateTimer;
    bool m_HasBlockedThisFrame;
    // 配置参数
    static constexpr float PREPARE_TIME = 0.1f;
    static constexpr float PERFECT_WINDOW = 0.15f;
    static constexpr float RECOVERY_TIME = 0.2f;

    static constexpr float PERFECT_SCALE = 2.5f;
    static constexpr float NORMAL_SCALE = 1.0f;

    static constexpr float DEFENSE_ENERGY_DRAIN_RATE = 15.0f;  // 每秒消耗精力
    static constexpr float NORMAL_DEFENSE_REDUCTION = 0.5f;  // 减伤50%
    static constexpr float BLOCK_ENERGY_COST = 20.0f;

    // 飞剑位置
    Vector3 m_OriginalSwordPosition;
    Vector3 m_DefensePosition;
    Vector3 m_OriginalSwordScale;
    Vector3 m_TrueSwordScale;
    // 音效
    class Audio* m_PerfectBlockSound;
    class Audio* m_DefenseBreakSound;
};