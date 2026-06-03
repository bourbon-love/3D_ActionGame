// ========== FlyingSword.h ==========
// 飛剣本体クラス（統合管理）
// 移動・アニメーション・攻撃・衝突・エフェクトの各サブシステムを統合管理する。
// 飛剣の状態機械（追従・準備・攻撃・帰還・連撃待機）を実装し、状態遷移を制御。
// プレイヤーとの連携インターフェースを提供し、戦闘システム全体の中核を担う。
#pragma once
#include "FrameWork\main.h"
#include "FrameWork\gameObject.h"
#include <string>

// 前向声明所有模块
class SwordMovementController;
class SwordAnimationManager;
class SwordAttackSystem;
class SwordCollisionHandler;
class SwordEffectsManager;
class AttackSystem;
class WuXingSwordAura;

// 飞剑状态枚举
enum class SwordState {
    Following,      // 跟随玩家
    Preparing,      // 准备攻击
    Attacking,      // 正在攻击
    Returning,      // 返回跟随位置
    Combo          // 连击等待
};

class FlyingSword : public GameObject {
public:
    // === 生命周期方法 ===
    void Init();
    void Draw();
    void Update();
    void Release();

    // === 主要控制接口 ===
    bool TriggerAttack();
    bool CanAttack() const;
    bool IsAttacking() const;
    void ResetCombo();
    void RecallSword();
    void FlyAway();                // 飞离屏幕
    void FlyBack();                // 飞回玩家
    void UpdateFlyAnimation(float deltaTime);  // 更新飞行动画

    // === 玩家交互接口 ===
    void SetPlayerTransform(const Vector3& position, const Vector3& rotation);
    void SetAttackSystem(AttackSystem* attackSystem);
    void SetDefenseMode(bool isDefending) { m_IsInDefenseMode = isDefending; }
    bool IsInDefenseMode() const { return m_IsInDefenseMode; }
    void SetDefenseTransform(const Vector3& position, const Vector3& rotation);
    // === 配置接口 ===
    void SetFollowOffset(const Vector3& offset);
    void SetFloating(bool enable, float amplitude = 0.3f, float speed = 2.0f);
    void SetSpinning(bool enable, const Vector3& rotSpeed = Vector3(0.0f, 5.0f, 0.0f));

    // === 状态查询接口 ===
    SwordState GetSwordState() const { return m_SwordState; }
    bool IsSpinning() const;
    Vector3 GetPosition() const { return m_Position; }
    Vector3 GetRotation() const { return m_Rotation; }
    bool IsFlyingAway() const { return m_IsFlyingAway; }
    bool IsFlyingBack() const { return m_IsFlyingBack; }
    // === 位置控制接口 ===
    void SetPosition(const Vector3& pos) { m_Position = pos; }
    void SetRotation(const Vector3& rot) { m_Rotation = rot; }

    // === 模块访问接口 ===
    SwordMovementController* GetMovementController() const { return m_MovementController; }
    SwordAnimationManager* GetAnimationManager() const { return m_AnimationManager; }
    SwordAttackSystem* GetAttackSystem() const { return m_AttackSystem; }
    SwordCollisionHandler* GetCollisionHandler() const { return m_CollisionHandler; }
    SwordEffectsManager* GetEffectsManager() const { return m_EffectsManager; }

    // === 特效接口 ===
    void EnableTrailEffect(bool enable);
    void TriggerHitEffect(const Vector3& position, const std::string& attackType);

private:
    // === 渲染相关 ===
    class ModelRenderer* m_ModelRenderer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    // === 核心状态 ===
    SwordState m_SwordState;
    float m_StateTimer;
    bool m_IsInitialized;
    bool m_IsInDefenseMode;
    // === 模块管理器 ===
    SwordMovementController* m_MovementController;
    SwordAnimationManager* m_AnimationManager;
    SwordAttackSystem* m_AttackSystem;
    SwordCollisionHandler* m_CollisionHandler;
    SwordEffectsManager* m_EffectsManager;
    WuXingSwordAura* m_WuXingAura;
    // === 状态转换参数 ===
    float m_PrepareTime;
    float m_ReturnTime;
    float m_ComboWaitTime;
    float m_ComboWaitTimer;

    // === 玩家状态缓存 ===
    Vector3 m_PlayerPosition;
    Vector3 m_PlayerRotation;

    bool m_IsFlyingAway;           // 是否正在飞离
    bool m_IsFlyingBack;           // 是否正在飞回
    float m_FlyAnimTimer;          // 动画计时器
    float m_FlyAnimDuration;       // 动画时长
    Vector3 m_FlyStartPos;         // 起始位置
    Vector3 m_FlyTargetPos;        // 目标位置

private:
    // === 初始化方法 ===
    void InitializeRenderingComponents();
    void InitializeModules();
    void InitializeStateParameters();

    // === 状态机方法 ===
    void UpdateStateMachine();
    void UpdateFollowing();
    void UpdatePreparing();
    void UpdateAttacking();
    void UpdateReturning();
    void UpdateComboWaiting();

    // === 状态转换方法 ===
    void TransitionToState(SwordState newState);
    bool ShouldTransitionToAttacking();
    bool ShouldTransitionToReturning();
    bool ShouldTransitionToCombo();

    // === 模块协调方法 ===
    void UpdateModules(float deltaTime);
    void SynchronizeModules();
    // === 清理方法 ===
    void CleanupRenderingComponents();
    void CleanupModules();

    // === 辅助方法 ===
    bool IsValidTransition(SwordState from, SwordState to) const;
    void LogStateTransition(SwordState from, SwordState to) const;
};