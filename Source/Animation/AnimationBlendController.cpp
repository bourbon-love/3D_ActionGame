// ========== AnimationBlendController.cpp ==========
#include "AnimationBlendController.h"
#include "FrameWork\player.h"
#include "Combat\PlayerCombatHandler.h"
#include "Animation\AnimationModel.h"
#include <stdio.h>
#include <algorithm>

AnimationBlendController::AnimationBlendController(PLAYER* player)
    : m_Player(player)
    , m_AnimationModel(nullptr)
    , m_CombatHandler(nullptr)
    , m_EnableCombatMovement(true)
    , m_CombatMoveSpeedMult(0.6f)
    , m_DebugFrameCounter(0)
{
    // 初始化混合状态
    m_BlendState = {};
    m_BlendState.isActive = false;
    m_BlendState.mode = BlendMode::NONE;
    m_BlendState.transitionSpeed = 5.0f;

    // 加载默认策略
    LoadDefaultStrategy();
}

AnimationBlendController::~AnimationBlendController() {
    StopBlending();
}

void AnimationBlendController::Initialize(AnimationModel* animModel, PlayerCombatHandler* combatHandler) {
    m_AnimationModel = animModel;
    m_CombatHandler = combatHandler;

    printf(" AnimationBlendController initialized\n");
}

void AnimationBlendController::LoadDefaultStrategy() {
    //  默认混合策略
    m_StrategyConfig.earlyPhaseWeight = 0.5f;    // 前期：平衡
    m_StrategyConfig.midPhaseWeight = 0.8f;      // 中期：攻击主导
    m_StrategyConfig.latePhaseWeight = 0.6f;     // 后期：允许更多移动

    m_StrategyConfig.forwardMoveWeight = 0.8f;   // 前进：攻击感强
    m_StrategyConfig.sideMoveWeight = 0.6f;      // 侧移：平衡
    m_StrategyConfig.backwardMoveWeight = 0.5f;  // 后退：移动感强

    m_StrategyConfig.transitionSpeed = 8.0f;     // 快速过渡

    printf(" Loaded default blend strategy\n");
}

void AnimationBlendController::Update(float deltaTime) {
    if (!m_BlendState.isActive) return;
    if (!m_AnimationModel) return;

    // 更新混合权重（平滑过渡）
    UpdateBlendWeight(deltaTime);

    // 更新帧计数
    m_BlendState.upperBodyFrame++;
    m_BlendState.lowerBodyFrame++;
    m_BlendState.elapsedTime += deltaTime;

    // 应用到动画模型
    ApplyBlendToAnimationModel();

    // 调试输出
    if (++m_DebugFrameCounter % 60 == 0) {
        printf(" Blend: %s(f%d) + %s(f%d), Weight=%.2f, Mode=%d\n",
            m_BlendState.upperBodyAnim.c_str(), m_BlendState.upperBodyFrame,
            m_BlendState.lowerBodyAnim.c_str(), m_BlendState.lowerBodyFrame,
            m_BlendState.blendWeight,
            (int)m_BlendState.mode);
    }
}

void AnimationBlendController::StartBlending(const std::string& upperAnim,
    const std::string& lowerAnim,
    float weight,
    BlendMode mode) {
    if (!m_AnimationModel) return;

    // 分别检查上半身和下半身动画是否改变
    bool upperAnimChanged = (m_BlendState.upperBodyAnim != upperAnim);
    bool lowerAnimChanged = (m_BlendState.lowerBodyAnim != lowerAnim);
    bool wasInactive = !m_BlendState.isActive;

    // 只有上半身动画改变时才重置上半身帧数
    if (wasInactive || upperAnimChanged) {
        m_BlendState.upperBodyFrame = 0;
        m_BlendState.elapsedTime = 0.0f;

        printf(" Upper body animation changed: %s (reset frame)\n", upperAnim.c_str());
    }

    if (wasInactive || lowerAnimChanged) {
        m_BlendState.lowerBodyFrame = 0;

        printf(" Lower body animation changed: %s (reset frame)\n", lowerAnim.c_str());
    }

    // 如果是新的混合组合，输出日志
    if (wasInactive || upperAnimChanged || lowerAnimChanged) {
        printf(" Blend update: %s + %s (weight %.2f, mode %d)\n",
            upperAnim.c_str(), lowerAnim.c_str(), weight, (int)mode);
    }

    m_BlendState.isActive = true;
    m_BlendState.mode = mode;
    m_BlendState.upperBodyAnim = upperAnim;
    m_BlendState.lowerBodyAnim = lowerAnim;
    m_BlendState.targetWeight = weight;
}
void AnimationBlendController::StopBlending() {
    m_BlendState.isActive = false;
    m_BlendState.mode = BlendMode::NONE;
    m_BlendState.upperBodyAnim = "";
    m_BlendState.lowerBodyAnim = "";

}

void AnimationBlendController::UpdateBlendWeight(float deltaTime) {
    if (!m_BlendState.isActive) return;

    // 平滑过渡到目标权重
    float diff = m_BlendState.targetWeight - m_BlendState.blendWeight;

    if (fabs(diff) > 0.01f) {
        float transitionSpeed = m_StrategyConfig.transitionSpeed;
        m_BlendState.blendWeight += diff * transitionSpeed * deltaTime;

        // 限制范围
        m_BlendState.blendWeight = std::max(0.0f, std::min(1.0f, m_BlendState.blendWeight));
    }
}

void AnimationBlendController::UpdateCombatMoveBlend(const Vector3& moveDirection,
    float attackProgress) {
    if (!m_CombatHandler || !m_AnimationModel) return;

    // 获取当前战斗动画
    std::string combatAnim = m_CombatHandler->GetCurrentCombatAnimation();

    // 计算移动动画
    std::string moveAnim = m_Player->CalculateMovementAnimation(moveDirection);

    // 计算混合权重（综合考虑攻击进度和移动方向）
    float progressWeight = CalculateBlendWeightByProgress(attackProgress);
    float directionWeight = CalculateBlendWeightByDirection(moveDirection);

    // 取平均值
    float finalWeight = (progressWeight + directionWeight) * 0.5f;

    // 启动混合
    StartBlending(combatAnim, moveAnim, finalWeight, BlendMode::COMBAT_MOVE);

  
}

float AnimationBlendController::CalculateBlendWeightByProgress(float attackProgress) {
    //  根据攻击进度阶段返回权重
    if (attackProgress < 0.3f) {
        // 前期：攻击刚开始，允许更多移动感
        return m_StrategyConfig.earlyPhaseWeight;
    }
    else if (attackProgress < 0.7f) {
        // 中期：攻击核心阶段，攻击动画主导
        return m_StrategyConfig.midPhaseWeight;
    }
    else {
        // 后期：攻击收尾，允许更多移动准备
        return m_StrategyConfig.latePhaseWeight;
    }
}

float AnimationBlendController::CalculateBlendWeightByDirection(const Vector3& moveDirection) {
    if (!m_Player) return 0.7f;

    // 计算移动方向相对于玩家朝向的点积
    Vector3 playerForward = m_Player->GetForward();
    float dotProduct = moveDirection * playerForward;

    //  前进：攻击感更强
    if (dotProduct > 0.5f) {
        return m_StrategyConfig.forwardMoveWeight;
    }
    //  侧移：平衡
    else if (fabs(dotProduct) < 0.5f) {
        return m_StrategyConfig.sideMoveWeight;
    }
    //  后退：移动感更强
    else {
        return m_StrategyConfig.backwardMoveWeight;
    }
}

void AnimationBlendController::ApplyBlendToAnimationModel() {
    if (!m_AnimationModel || !m_BlendState.isActive) return;

    m_AnimationModel->Update(
        m_BlendState.upperBodyAnim.c_str(), m_BlendState.upperBodyFrame,
        m_BlendState.lowerBodyAnim.c_str(), m_BlendState.lowerBodyFrame,
        m_BlendState.blendWeight
    );
}

void AnimationBlendController::PrintBlendState() const {
    printf("\n=== Animation Blend State ===\n");
    printf("Active: %s\n", m_BlendState.isActive ? "YES" : "NO");
    printf("Mode: %d\n", (int)m_BlendState.mode);
    printf("Upper: %s (frame %d)\n", m_BlendState.upperBodyAnim.c_str(), m_BlendState.upperBodyFrame);
    printf("Lower: %s (frame %d)\n", m_BlendState.lowerBodyAnim.c_str(), m_BlendState.lowerBodyFrame);
    printf("Weight: %.2f → %.2f\n", m_BlendState.blendWeight, m_BlendState.targetWeight);
    printf("Elapsed: %.2fs\n", m_BlendState.elapsedTime);
    printf("============================\n\n");
}

void AnimationBlendController::PrintStrategy() const {
    printf("\n=== Blend Strategy Config ===\n");
    printf("Early Phase: %.2f\n", m_StrategyConfig.earlyPhaseWeight);
    printf("Mid Phase:   %.2f\n", m_StrategyConfig.midPhaseWeight);
    printf("Late Phase:  %.2f\n", m_StrategyConfig.latePhaseWeight);
    printf("Forward:     %.2f\n", m_StrategyConfig.forwardMoveWeight);
    printf("Side:        %.2f\n", m_StrategyConfig.sideMoveWeight);
    printf("Backward:    %.2f\n", m_StrategyConfig.backwardMoveWeight);
    printf("Transition:  %.2f\n", m_StrategyConfig.transitionSpeed);
    printf("=============================\n\n");
}