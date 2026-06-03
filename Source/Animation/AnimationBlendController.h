// ========== AnimationBlendController.h ==========
// 动画混合控制器 - 处理战斗移动的动画混合
#pragma once
#include "FrameWork\vector3.h"
#include <string>

class AnimationModel;
class PLAYER;
class PlayerCombatHandler;

// 混合模式
enum class BlendMode {
    NONE,              // 无混合（单一动画）
    COMBAT_MOVE,       // 战斗移动混合
    TRANSITION         // 过渡混合
};

// 混合状态
struct AnimationBlendState {
    bool isActive;                  // 是否启用混合
    BlendMode mode;                 // 当前混合模式

    std::string upperBodyAnim;      // 上半身动画（攻击）
    std::string lowerBodyAnim;      // 下半身动画（移动）
    unsigned int upperBodyFrame;    // 上半身帧
    unsigned int lowerBodyFrame;    // 下半身帧

    float blendWeight;              // 混合权重 (0=纯下半身, 1=纯上半身)
    float targetWeight;             // 目标权重（用于平滑过渡）
    float transitionSpeed;          // 过渡速度

    float elapsedTime;              // 已播放时间
    float duration;                 // 总时长
};

// 混合策略配置
struct BlendStrategyConfig {
    float earlyPhaseWeight;         // 攻击前期权重（0-30%）
    float midPhaseWeight;           // 攻击中期权重（30-70%）
    float latePhaseWeight;          // 攻击后期权重（70-100%）

    float forwardMoveWeight;        // 前进时权重
    float sideMoveWeight;           // 侧移时权重
    float backwardMoveWeight;       // 后退时权重

    float transitionSpeed;          // 权重过渡速度
};

class AnimationBlendController {
private:
    PLAYER* m_Player;
    AnimationModel* m_AnimationModel;
    PlayerCombatHandler* m_CombatHandler;

    AnimationBlendState m_BlendState;
    BlendStrategyConfig m_StrategyConfig;

    // 配置参数
    bool m_EnableCombatMovement;    // 是否允许战斗移动
    float m_CombatMoveSpeedMult;    // 战斗移动速度倍率

    // 调试
    int m_DebugFrameCounter;

public:
    AnimationBlendController(PLAYER* player);
    ~AnimationBlendController();

    // === 初始化 ===
    void Initialize(AnimationModel* animModel, PlayerCombatHandler* combatHandler);
    void LoadDefaultStrategy();

    // === 更新 ===
    void Update(float deltaTime);

    // === 混合控制 ===
    void StartBlending(const std::string& upperAnim, const std::string& lowerAnim,
        float weight, BlendMode mode = BlendMode::COMBAT_MOVE);
    void StopBlending();
    void UpdateBlendWeight(float deltaTime);

    // === 智能混合决策 ===
    void UpdateCombatMoveBlend(const Vector3& moveDirection, float attackProgress);
    float CalculateBlendWeightByProgress(float attackProgress);
    float CalculateBlendWeightByDirection(const Vector3& moveDirection);

    // === 配置 ===
    void SetCombatMovementEnabled(bool enabled) { m_EnableCombatMovement = enabled; }
    void SetCombatMoveSpeed(float multiplier) { m_CombatMoveSpeedMult = multiplier; }
    void SetBlendStrategy(const BlendStrategyConfig& config) { m_StrategyConfig = config; }

    // === 查询 ===
    bool IsBlending() const { return m_BlendState.isActive; }
    bool IsCombatMovementEnabled() const { return m_EnableCombatMovement; }
    float GetCombatMoveSpeedMultiplier() const { return m_CombatMoveSpeedMult; }
    float GetCurrentBlendWeight() const { return m_BlendState.blendWeight; }
    BlendMode GetBlendMode() const { return m_BlendState.mode; }

    // === 调试 ===
    void PrintBlendState() const;
    void PrintStrategy() const;

private:
    // 辅助方法
    void ApplyBlendToAnimationModel();
    void SmoothTransitionWeight(float deltaTime);
};