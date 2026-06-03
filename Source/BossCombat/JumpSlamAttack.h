#pragma once
#include "BossAttackPattern.h"

class JumpSlamAttack : public BossAttackPattern {
private:
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 跳跃运动相关
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool m_IsInAir;              // 是否在空中
    bool m_IsHovering;           // 是否在悬停
    bool m_IsRising;             // 是否正在上升
    bool m_IsFalling;            // 是否正在下落

    float m_HoverTimer;          // 悬停计时器
    float m_HoverDuration;       // 悬停持续时间
    float m_JumpHeight;          // 跳跃高度（画面外）
    float m_RiseSpeed;           // 上升速度（可调参数）
    float m_FallSpeed;           // 下落速度（可调参数）
    float m_GroundWindupDuration;  // 地面蓄力时长
    float m_GroundWindupTimer;     // 地面蓄力计时器
    int m_GroundWindupFrames;      // 地面蓄力播放帧数

    Vector3 m_LaunchPosition;    // 起跳位置
    Vector3 m_LandPosition;      // 落地位置

    bool m_IsPartOfCombo;        // 是否作为连击的一部分
    bool m_IsLastInCombo;        // 是否是连击的最后一跳
    int m_ComboJumpIndex;        // 当前是第几跳（0-based）

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 动画关键帧
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static const int GROUND_WINDUP_END = 20;    // 地面蓄力结束
    static const int RAISE_HAND_START = 20;     // 抬手开始
    static const int RAISE_HAND_END = 70;       // 抬手结束（定格帧）
    static const int SLAM_START = 71;           // 砸地开始
    static const int SLAM_IMPACT = 120;         // 落地冲击帧
    static const int SLAM_END = 160;            // 完整恢复结束
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 警示圈跟随逻辑
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool m_WarningFollowsPlayer;
    bool m_TargetLocked;
    float m_WarningFollowTime;
    float m_WarningLockDelay;

    float m_LandingHoldDuration;   // 落地定格时长
    float m_LandingHoldTimer;      // 落地定格计时器
    bool m_IsLandingHold;          // 是否在落地定格中

public:
    JumpSlamAttack(Boss* boss, const AttackConfig& config);

    void Update(float deltaTime) override;
    void OnTelegraphStart() override;
    void OnWindupStart() override;
    void OnActiveStart() override;
    void OnRecoveryStart() override;
    Vector3 CalculateHitboxPosition() override;

    void SetComboInfo(bool isPartOfCombo, bool isLastInCombo, int comboIndex);
    void SetHoverDuration(float duration) { m_HoverDuration = duration; }

private:
    void UpdateJumpMotion(float deltaTime);
    void UpdateAnimationFrame();
    void UpdateWarningFollow();
    void UpdateWarningLock();

    int GetComboStartFrame() const;
    int GetComboEndFrame() const;
};