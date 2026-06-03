#pragma once
#include "FrameWork\gameObject.h"
#include "MapFramework\AreaConfig.h"
#include <vector>

enum class AreaType;
class PLAYER;
class Polygon2D;
class Score;
class AreaManager;        

// 游戏状态
enum class GameState {
    INITIALIZING,      // 初始化中
    PLAYING,           // 游戏进行中
    AREA_TRANSITION,   // 房间切换中
    GAME_COMPLETE,     // 游戏完成
    GAME_OVER          // 游戏结束
};

// GameManager.h
class GameManager : public GameObject {
private:
    GameState m_GameState;
    int m_CurrentQuadrantIndex;

    // 游戏统计
    int m_TotalEnemiesKilled;
    float m_TotalPlayTime;

    // 玩家引用
    PLAYER* m_Player;
    Vector3 m_DefaultSpawnPosition;

    // 临时胜利界面
    bool m_ShowVictoryScreen;
    Polygon2D* m_VictoryBackground;
    Score* m_VictoryScore;
    bool m_ImmediateTransitionRequested;
    float m_TransitionDelay;                
    float m_TransitionTimer;

public:
    GameManager();
    ~GameManager();

    // ========== GameObject 接口 ==========
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // ========== 象限系统 ==========
    void InitializeQuadrantSequence();
    void StartFirstQuadrant();
    void TransitionToNextQuadrant();
    void StartFinalArea();

    void PrintCurrentStatus() const;


    // ========== 游戏流程管理 ==========
    void GameComplete();
    void GameOver();
    void RestartGame();

    // ========== 事件处理 ==========
    void OnEnemyKilled();
    void DebugTeleportToBoss();
    // ========== 状态查询 ==========
    GameState GetGameState() const { return m_GameState; }
    int GetCurrentQuadrantNumber() const { return m_CurrentQuadrantIndex + 1; }  //  新增
    int GetTotalQuadrants() const { return 4; }  
    int GetTotalEnemiesKilled() const { return m_TotalEnemiesKilled; }
    float GetTotalPlayTime() const { return m_TotalPlayTime; }
    void TriggerDelayedTransition(float delay) {
        m_ImmediateTransitionRequested = true;
        m_TransitionDelay = delay;
        m_TransitionTimer = 0.0f;
    }
    // ========== 玩家管理 ==========
    void ResetPlayerPosition(const Vector3& position);
    void SetDefaultSpawnPosition(const Vector3& position);

    // ========== UI 相关 ==========
    void ShowVictoryScreen();

private:
    // ========== 初始化方法 ==========
    void InitializeManagers();
    void CreatePlayer();

    // ========== 更新方法 ==========
    void UpdateGameplay();
    void UpdateAreaTransition();
    void UpdateGameComplete();
    void UpdateGameOver();

    // ========== 内部辅助方法 ==========
    ActiveQuadrant DetermineQuadrantFromConfig(const AreaConfig& config);

};