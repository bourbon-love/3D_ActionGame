// ========== CombatAnimationManager.cpp ==========
#include "FrameWork\main.h"
#include "Framework\modelRenderer.h"
#include "Framework\manager.h"
#include "CombatAnimationManager.h"
#include "FrameWork/player.h"
#include "Sword\FlyingSword.h"
#include "Animation\AnimationModel.h"
#include "Sword\SwordAttackSystem.h"

// 静态配置数据初始化
const CombatAnimationConfig CombatAnimationManager::s_ComboConfigs[4] = {

    // 第2击：50帧 ÷ 60fps = 0.83秒
    {"combat2", "PowerThrust", 0.8f, 0.83f, 1.0f, 3.5f, true},

    // 第3击：110帧 ÷ 60fps = 1.83秒
    {"combat3", "Uppercut", 0.8f, 1.83f, 1.0f, 3.0f, true},

    // 第4击：190帧 ÷ 60fps = 3.17秒
    {"combat4", "Sweep", 0.8f, 3.17f, 1.0f, 2.5f, true},

    // 第5击：190帧 ÷ 60fps = 3.17秒
    {"combat5", "CircleSweep", 2.5f, 3.17f, 0.8f, 2.0f, true},

};
std::map<std::string, float> CombatAnimationManager::s_PlayerAnimationLengths;

CombatAnimationManager::CombatAnimationManager(PLAYER* player, FlyingSword* sword)
    : m_Player(player), m_Sword(sword), m_PlayerAnimationModel(nullptr)
{
    // 初始化同步状态
    m_SyncState = {};
    m_SyncState.isActive = false;
    m_SyncState.currentComboIndex = -1;

    // 初始化动画长度数据
    if (s_PlayerAnimationLengths.empty()) {
        InitializeAnimationLengths();
    }
}

CombatAnimationManager::~CombatAnimationManager() {
    EndCurrentAnimation();
}

void CombatAnimationManager::Initialize() {
    PrintConfigInfo();
}

void CombatAnimationManager::SetPlayerAnimationModel(AnimationModel* model)
{
    m_PlayerAnimationModel = model;
}

void CombatAnimationManager::InitializeAnimationLengths() {
    s_PlayerAnimationLengths = {
        {"combat1", 0.8f},   
        {"combat2", 1.1f},
        {"combat3", 1.3f},
        {"combat4", 1.6f},
        {"combat5", 2.2f},
        {"Idle", 2.0f},
        {"Run", 1.0f},
        {"RunLeft", 1.0f},
        {"RunRight", 1.0f},
        {"RunBack", 1.0f}
    };

    printf("Player animation lengths initialized\n");
}

void CombatAnimationManager::StartCombatAnimation(int comboIndex) {
    if (comboIndex < 0 || comboIndex >= 4) {
        printf("Invalid combo index: %d\n", comboIndex);
        return;
    }

    // 结束当前动画
    if (m_SyncState.isActive) {
        EndCurrentAnimation();
    }

    const auto& config = s_ComboConfigs[comboIndex];

    // 计算同步参数
    float syncedDuration = CalculateSyncedDuration(comboIndex);
    float playerSpeed = CalculatePlayerSpeedMultiplier(comboIndex);

    // 检查速度是否合理
    if (!IsAnimationSpeedReasonable(comboIndex)) {
        printf("Warning: Animation speed for combo %d may look unnatural (%.2fx)\n",
            comboIndex + 1, playerSpeed);
    }

    // 设置同步状态
    m_SyncState.isActive = true;
    m_SyncState.currentComboIndex = comboIndex;
    m_SyncState.syncedDuration = syncedDuration;
    m_SyncState.playerProgress = 0.0f;
    m_SyncState.swordProgress = 0.0f;
    m_SyncState.elapsedTime = 0.0f;
    m_SyncState.startTime = 0.0f;
    m_SyncState.currentPlayerAnimation = config.playerAnimationName;

    // 通知开始回调
    if (m_OnAnimationStart) {
        m_OnAnimationStart(comboIndex, syncedDuration);
    }

    printf("Started combat animation %d: %s (%.2fs, speed %.2fx)\n",
        comboIndex + 1,
        config.playerAnimationName.c_str(),
        syncedDuration,
        playerSpeed);
}

void CombatAnimationManager::UpdateSynchronization(float deltaTime) {
    if (!m_SyncState.isActive) return;

    m_SyncState.elapsedTime += deltaTime;
    float progress = m_SyncState.elapsedTime / m_SyncState.syncedDuration;

    if (m_PlayerAnimationModel) {
        const auto& config = s_ComboConfigs[m_SyncState.currentComboIndex];

        // 基于60FPS计算原始动画的总帧数
        float baseAnimationLength = config.playerBaseLength;
        int totalFramesInOriginalAnim = (int)(baseAnimationLength * 60.0f);

        // 计算当前应该播放的帧（基于进度）
        int currentFrame = (int)(progress * totalFramesInOriginalAnim);

        // 限制帧数范围
        currentFrame = std::max(0, std::min(currentFrame, totalFramesInOriginalAnim - 1));

      

        m_PlayerAnimationModel->Update(m_SyncState.currentPlayerAnimation.c_str(), currentFrame);
    }

    // 进度更新回调
    if (m_OnProgressUpdate) {
        m_OnProgressUpdate(progress, progress);
    }

    // 检查完成
    if (progress >= 1.0f) {
        printf("[END] Animation %d completed after %.3fs\n",
            m_SyncState.currentComboIndex + 1, m_SyncState.elapsedTime);
        EndCurrentAnimation();
    }
}
void CombatAnimationManager::EndCurrentAnimation() {
    if (!m_SyncState.isActive) return;

    int endedCombo = m_SyncState.currentComboIndex;

    // 重置状态
    m_SyncState.isActive = false;
    m_SyncState.currentComboIndex = -1;
    m_SyncState.playerProgress = 0.0f;
    m_SyncState.swordProgress = 0.0f;

    // 通知结束回调
    if (m_OnAnimationEnd) {
        m_OnAnimationEnd(endedCombo);
    }

    printf("Combat animation %d ended\n", endedCombo + 1);
}

float CombatAnimationManager::CalculateSyncedDuration(int comboIndex) const {
    if (comboIndex < 0 || comboIndex >= 4) return 0.35f;

    // 直接使用配置的目标时长
    return s_ComboConfigs[comboIndex].targetDuration;
}

float CombatAnimationManager::CalculatePlayerSpeedMultiplier(int comboIndex) const {
    if (comboIndex < 0 || comboIndex >= 4) return 1.0f;

    const auto& config = s_ComboConfigs[comboIndex];

    if (!config.allowSpeedAdjustment) {
        return 1.0f;
    }

    float playerLength = config.playerBaseLength;
    float targetDuration = config.targetDuration;

    float calculatedSpeed = playerLength / targetDuration;

    // 限制在合理范围内
    calculatedSpeed = fmaxf(calculatedSpeed, config.minSpeedMultiplier);
    calculatedSpeed = fminf(calculatedSpeed, config.maxSpeedMultiplier);

    return calculatedSpeed;
}

bool CombatAnimationManager::IsAnimationSpeedReasonable(int comboIndex) const {
    float speed = CalculatePlayerSpeedMultiplier(comboIndex);
    return speed >= 0.5f && speed <= 3.0f; // 合理的速度范围
}

float CombatAnimationManager::GetCurrentProgress() const {
    if (!m_SyncState.isActive) return 1.0f;

    if (m_SyncState.syncedDuration <= 0.0f) {
        return 1.0f;  // 防止除以零
    }

    float progress = m_SyncState.elapsedTime / m_SyncState.syncedDuration;
    return std::min(progress, 1.0f);  // 限制在 0-1 范围内
 }

void CombatAnimationManager::PrintConfigInfo() const {
    printf("\n=== Combat Animation Configuration ===\n");
    for (int i = 0; i < 4; i++) {
        const auto& config = s_ComboConfigs[i];
        float speed = CalculatePlayerSpeedMultiplier(i);

        printf("Combo %d: %s -> Duration: %.2fs, Speed: %.2fx, Reasonable: %s\n",
            i + 1,
            config.playerAnimationName.c_str(),
            config.targetDuration,
            speed,
            IsAnimationSpeedReasonable(i) ? "Yes" : "No");
    }
    printf("=====================================\n\n");
}

void CombatAnimationManager::PrintSyncStatus() const {
    if (!m_SyncState.isActive) {
        printf("No active combat animation\n");
        return;
    }

    printf("Combat Animation Status - Combo %d:\n", m_SyncState.currentComboIndex + 1);
    printf("  Animation: %s\n", m_SyncState.currentPlayerAnimation.c_str());
    printf("  Progress: %.1f%%\n", GetCurrentProgress() * 100);
    printf("  Duration: %.2fs\n", m_SyncState.syncedDuration);
}

// 配置调整方法
void CombatAnimationManager::AdjustComboTiming(int comboIndex, float newDuration) {
    if (comboIndex < 0 || comboIndex >= 4) return;

    printf("Adjusted combo %d duration to %.2fs\n", comboIndex + 1, newDuration);
}

float CombatAnimationManager::GetPlayerAnimationLength(const std::string& animationName) {
    auto it = s_PlayerAnimationLengths.find(animationName);
    if (it != s_PlayerAnimationLengths.end()) {
        return it->second;
    }
    return 1.0f; // 默认值
}

void CombatAnimationManager::SetPlayerAnimationLength(const std::string& animationName, float length) {
    s_PlayerAnimationLengths[animationName] = length;
    printf("Set animation '%s' length to %.2fs\n", animationName.c_str(), length);
}
