// ========== CombatAnimationManager.h ==========
// プレイヤー・飛剣戦闘アニメーション同期システム
// プレイヤーと飛剣のアニメーションタイミングを統合管理し、一体感のある戦闘演出を実現。
// 各連撃段階の目標時間を設定し、プレイヤーアニメーション速度を自動調整する。
// 同期状態を追跡し、アニメーション開始・進行・終了時のコールバックを提供する。
#pragma once
#include "FrameWork\gameObject.h"
#include <string>
#include <map>
#include <functional>

class PLAYER;
class FlyingSword;
class AnimationModel;

// 单个连击动画的配置
struct CombatAnimationConfig {
    std::string playerAnimationName;     
    std::string swordAnimationType;      
    float targetDuration;                
    float playerBaseLength;              
    float minSpeedMultiplier;           
    float maxSpeedMultiplier;           
    bool allowSpeedAdjustment;           
};

// 动画同步状态
struct AnimationSyncState {
    bool isActive;
    int currentComboIndex;
    float syncedDuration;
    float playerProgress;
    float swordProgress;
    float startTime;
    float elapsedTime;
    std::string currentPlayerAnimation;
};

class CombatAnimationManager {
public:
    // 静态配置数据
    static const CombatAnimationConfig s_ComboConfigs[4];
    static std::map<std::string, float> s_PlayerAnimationLengths;

private:
    // 引用对象
    PLAYER* m_Player;
    FlyingSword* m_Sword;
    AnimationModel* m_PlayerAnimationModel;

    // 同步状态
    AnimationSyncState m_SyncState;

    // 回调函数
    std::function<void(int, float)> m_OnAnimationStart;
    std::function<void(int)> m_OnAnimationEnd;
    std::function<void(float, float)> m_OnProgressUpdate;

public:
    CombatAnimationManager(PLAYER* player, FlyingSword* sword);
    ~CombatAnimationManager();

    // 初始化和配置
    void Initialize();
    void SetPlayerAnimationModel(AnimationModel* model);

    // 主要接口
    void StartCombatAnimation(int comboIndex);
    void UpdateSynchronization(float deltaTime);
    void EndCurrentAnimation();

    // 配置管理
    static void InitializeAnimationLengths();
    static float GetPlayerAnimationLength(const std::string& animationName);
    static void SetPlayerAnimationLength(const std::string& animationName, float length);

    // 计算方法
    float CalculateSyncedDuration(int comboIndex) const;
    float CalculatePlayerSpeedMultiplier(int comboIndex) const;
    bool IsAnimationSpeedReasonable(int comboIndex) const;

    // 状态查询
    bool IsAnimationActive() const { return m_SyncState.isActive; }
    float GetCurrentProgress() const;
    int GetCurrentComboIndex() const { return m_SyncState.currentComboIndex; }
    const AnimationSyncState& GetSyncState() const { return m_SyncState; }

    // 回调设置
    void SetOnAnimationStart(std::function<void(int, float)> callback) { m_OnAnimationStart = callback; }
    void SetOnAnimationEnd(std::function<void(int)> callback) { m_OnAnimationEnd = callback; }
    void SetOnProgressUpdate(std::function<void(float, float)> callback) { m_OnProgressUpdate = callback; }

    // 调试工具
    void PrintConfigInfo() const;
    void PrintSyncStatus() const;

    // 配置调整接口（供运行时调试使用）
    void AdjustComboTiming(int comboIndex, float newDuration);
    void ResetToDefaultTimings();
};