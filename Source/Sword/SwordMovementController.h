// ========== SwordMovementController.h ==========
// 飛剣移動制御システム
// 飛剣の位置計算と移動ロジックを管理する。
// プレイヤー追従、攻撃準備、攻撃実行、帰還など各状態での位置更新を処理。
// 浮遊アニメーション効果と攻撃時の軌道計算を実装している。
#pragma once
#include "FrameWork\vector3.h"

// 前向声明
class FlyingSword;

class SwordMovementController {
public:
    SwordMovementController(FlyingSword* sword);
    ~SwordMovementController();

    // === 主要更新接口 ===
    void Update(float deltaTime);

    // === 移动控制接口 ===
    void UpdateFollowing();
    void UpdatePreparing(float progress);
    void UpdateReturning();
    void MoveToTarget(float speed);

    // === 位置计算接口 ===
    Vector3 GetFollowPosition() const;
    Vector3 GetDefaultFollowPosition() const;
    Vector3 GetAttackPosition() const;
    Vector3 GetVirtualAttackPoint() const;

    // === 配置接口 ===
    void SetPlayerTransform(const Vector3& position, const Vector3& rotation);
    void SetFollowOffset(const Vector3& offset) { m_FollowOffset = offset; }
    void SetFloating(bool enable, float amplitude = 0.3f, float speed = 2.0f);
    void SetTargetPosition(const Vector3& target) { m_TargetPosition = target; }
    void SetStartPosition(const Vector3& start) { m_StartPosition = start; }

    // === 状态查询接口 ===
    bool IsValidPosition(const Vector3& pos) const;
    bool ShouldForceRecall() const;

    // === 浮动动画接口 ===
    void UpdateFloatingAnimation();
    float GetFloatOffset() const;

private:
    // === 核心引用 ===
    FlyingSword* m_Sword;               // 主飞剑对象的引用

    // === 移动参数 ===
    float m_MoveSpeed;                  // 基础移动速度
    float m_AttackSpeed;                // 攻击时移动速度
    float m_ReturnSpeed;                // 返回时移动速度

    // === 跟随参数 ===
    Vector3 m_FollowOffset;             // 跟随偏移
    float m_FloatAmplitude;             // 浮动幅度
    float m_FloatSpeed;                 // 浮动速度
    float m_FloatTimer;                 // 浮动计时器

    // === 位置状态 ===
    Vector3 m_PlayerPosition;           // 玩家位置
    Vector3 m_PlayerRotation;           // 玩家旋转
    Vector3 m_TargetPosition;           // 目标位置
    Vector3 m_StartPosition;            // 起始位置

    // === 攻击相关位置 ===
    float m_AttackDistance;             // 攻击距离
    float m_AttackPointDistance;        // 攻击点距离

    // === 优化参数 ===
    float m_UpdateTimer;                // 更新计时器
    float m_UpdateFrequency;            // 更新频率
    Vector3 m_CachedFollowPosition;     // 缓存的跟随位置

private:
    // === 内部辅助方法 ===
    bool ShouldUpdateFollowPosition(float deltaTime);
    Vector3 CalculatePlayerForward() const;
    float CalculateDistanceToPlayer(const Vector3& position) const;
};