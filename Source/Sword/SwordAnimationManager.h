// ========== SwordAnimationManager.h ==========
// 飛剣アニメーション管理システム
// 突き・アッパーカット・横薙ぎ・円形斬撃・連続攻撃など各攻撃のアニメーションを制御。
// 攻撃進行度に応じて飛剣の位置と回転を補間し、滑らかな動きを実現する。
// プレイヤーの状態と同期して攻撃モーションのタイミングを調整する。
#pragma once
#include "FrameWork\vector3.h"
#include <string>

// 前向声明
class FlyingSword;

// 动画类型枚举
enum class SwordAnimationType {
    Thrust,
    Uppercut,
    Sweep,
    CircleSweep,
    Barrage,
    Idle
};

class SwordAnimationManager {
public:
    SwordAnimationManager(FlyingSword* sword);
    ~SwordAnimationManager();

    // === 主要更新接口 ===
    void Update(float deltaTime);

    // === 动画控制接口 ===
    void StartAnimation(SwordAnimationType type, int comboIndex = 0);
    void StopAnimation();
    void SetSpinning(bool enable, const Vector3& rotSpeed = Vector3(0.0f, 5.0f, 0.0f));

    // === 状态查询接口 ===
    bool IsAnimating() const { return m_IsAnimating; }
    bool IsSpinning() const { return m_IsSpinning; }
    SwordAnimationType GetCurrentAnimationType() const { return m_CurrentAnimationType; }
    float GetAnimationProgress() const { return m_AnimationProgress; }

    // === 配置接口 ===
    void SetAttackDurations(const float durations[6]);
    void SetPlayerTransform(const Vector3& position, const Vector3& rotation);

private:
    // === 核心引用 ===
    FlyingSword* m_Sword;

    // === 动画状态 ===
    bool m_IsAnimating;
    bool m_IsSpinning;
    SwordAnimationType m_CurrentAnimationType;
    int m_CurrentComboIndex;
    float m_AnimationTimer;
    float m_AnimationDuration;
    float m_AnimationProgress;

    // === 动画参数 ===
    float m_AttackDurations[6];
    Vector3 m_RotationSpeed;
    Vector3 m_BaseRotation;
    Vector3 m_AttackRotationStart;
    Vector3 m_AttackRotationTarget;

    // === 玩家状态 ===
    Vector3 m_PlayerPosition;
    Vector3 m_PlayerRotation;

    // === 刺击动画参数 ===
    struct ThrustAnimation {
        float backPullDistance;
        float forwardDistance;
        float returnTimeRatio;
    };

    // === 横扫动画参数 ===
    Vector3 m_SweepLeftPos;
    Vector3 m_SweepCenterPos;
    Vector3 m_SweepRightPos;

    // === 圆形横扫动画参数 ===
    Vector3 m_CircleCenter;
    float m_CircleRadius;
    float m_CircleStartAngle;

    // === 万剑齐发动画参数 ===
    Vector3 m_BarrageStartPos;
    Vector3 m_BarrageDirection;
    bool m_IsBarrageInitialized;

private:
    // === 动画更新方法 ===
    void UpdateThrustAnimation(float progress);
    void UpdateUppercutAnimation(float progress);
    void UpdateSweepAnimation(float progress);
    void UpdateCircleSweepAnimation(float progress);
    void UpdateBarrageAnimation(float progress);
    void UpdateSpinningAnimation();

    // === 动画设置方法 ===
    void SetupThrustAnimation(int comboIndex);
    void SetupUppercutAnimation();
    void SetupSweepAnimation();
    void SetupCircleSweepAnimation();
    void SetupBarrageAnimation();

    // === 辅助方法 ===
    Vector3 CalculatePlayerForward() const;
    Vector3 NormalizeAngle(Vector3 angle) const;
    Vector3 LerpRotation(const Vector3& start, const Vector3& end, float t) const;
    Vector3 LerpPosition(const Vector3& start, const Vector3& end, float t) const;
    float EaseInOutQuad(float t) const;
    float EaseInOutQuart(float t) const;

    // === 横扫相关方法 ===
    void CalculateSweepPositions(const Vector3& attackDirection);
    Vector3 CalculateArcPosition(float t) const;
    Vector3 CalculateArcDirection(float t) const;

    // === 万剑齐发相关方法 ===
    void InitializeBarrageAnimation();
    void ApplyBarrageStrikeAnimation(float strikeProgress);
    void UpdateBarragePosition(float progress);
};