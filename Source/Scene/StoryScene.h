// ========== StoryScene.h  ==========
#pragma once
#include "Scene\scene.h"
#include "FrameWork\polygon.h"
#include "MapFramework\TerrainPreloader.h"

class StoryScene : public Scene {
private:
    // ===== 故事状态 =====
    enum class StoryState {
        FirstImage,
        SecondImage,
        Complete
    };

    StoryState m_StoryState;
    float m_Timer;

    // ===== 时间配置 =====
    float m_FirstImageDuration;
    float m_SecondImageDuration;
    float m_DisplayDuration;
    int m_MaxLines;

    // ===== 显示元素 =====
    Polygon2D* m_Background;
    Polygon2D* m_FirstStoryImage;
    Polygon2D* m_SecondStoryImage;
    Polygon2D* m_TextMask;

    // ===== 进度条 =====
    Polygon2D* m_LoadingBar;
    Polygon2D* m_LoadingProgress;
    Polygon2D* m_HintText;

    float m_TargetProgress;      
    float m_CurrentProgress;     
    float m_ProgressSpeed;

    float m_HintBlinkTimer;
    bool m_ShowLoadingBar;

    // ===== 地形预加载 =====
    TerrainPreloader* m_TerrainPreloader;
    bool m_TerrainLoadStarted;

    // ===== 初始化和更新函数 =====
    void InitializeStoryImages();
    void CreateLoadingUI();
    void UpdateLineDisplay();
    void UpdateTerrainLoadProgress();
    void UpdateProgressBar(float deltaTime);


    // ===== 状态切换 =====
    void AdvanceToNextImage();
    void ShowCompletionPrompt();

    // ===== 地形预加载 =====
    void StartTerrainPreload();

public:
    void Init() override;
    void Uninit() override;
    void Update() override;
    void Draw() override;
};