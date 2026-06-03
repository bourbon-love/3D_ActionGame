// ========== StoryScene.cpp ==========
#include "StoryScene.h"
#include "FrameWork\main.h"
#include "FrameWork\input.h"
#include "FrameWork\manager.h"
#include "FrameWork\game.h"
#include "FrameWork\renderer.h"
#include "MapFramework\TerrainPreloader.h"
#include <cmath>
#include "Scene\title.h"
#include "FrameWork\audio.h"
using namespace std;

void StoryScene::Init() {

    // ===== 状态初始化 =====
    m_StoryState = StoryState::FirstImage;
    m_Timer = 0.0f;
    m_FirstImageDuration = 10.0f;
    m_SecondImageDuration = 12.0f;
    m_DisplayDuration = m_FirstImageDuration;
    m_MaxLines = 12;
    m_HintBlinkTimer = 0.0f;

    m_TargetProgress = 0.0f;
    m_CurrentProgress = 0.0f;
    m_ProgressSpeed = 2.0f;

    // ===== 地形预加载 =====
    m_TerrainPreloader = new TerrainPreloader();
    m_TerrainLoadStarted = false;
    m_ShowLoadingBar = false;

    // ===== 创建显示元素 =====
    InitializeStoryImages();
    CreateLoadingUI();

}

void StoryScene::Uninit() {
    // 1. 删除TerrainPreloader
    if (m_TerrainPreloader) {
        m_TerrainPreloader->CancelLoad();
        delete m_TerrainPreloader;
        m_TerrainPreloader = nullptr;
    }

    if (m_Background) m_Background->Release();
    if (m_FirstStoryImage) m_FirstStoryImage->Release();
    if (m_SecondStoryImage) m_SecondStoryImage->Release();
    if (m_TextMask) m_TextMask->Release();
    if (m_LoadingBar) m_LoadingBar->Release();
    if (m_LoadingProgress) m_LoadingProgress->Release();
    if (m_HintText) m_HintText->Release();  

    // 3. 清空指针
    m_Background = nullptr;
    m_FirstStoryImage = nullptr;
    m_SecondStoryImage = nullptr;
    m_TextMask = nullptr;
    m_LoadingBar = nullptr;
    m_LoadingProgress = nullptr;
    m_HintText = nullptr; 

    if (Title::m_TitleBgm) {
        Title::m_TitleBgm->Uninit();
        delete Title::m_TitleBgm;
        Title::m_TitleBgm = nullptr;
    }
    // 4. 调用基类
    Scene::Uninit();
}
void StoryScene::InitializeStoryImages() {
    //// 黑色背景
    //m_Background = AddGameObject<Polygon2D>(0);
    //m_Background->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, "asset\\texture\\black.png");

    // 第一张故事图片
    m_FirstStoryImage = AddGameObject<Polygon2D>(1);
    m_FirstStoryImage->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, "asset\\texture\\story1.png");

    // 第二张故事图片(初始隐藏)
    m_SecondStoryImage = AddGameObject<Polygon2D>(1);
    m_SecondStoryImage->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, "asset\\texture\\story2.png");
    m_SecondStoryImage->SetScale(Vector3(0.0f, 0.0f, 1.0f));
    // 文字遮罩
    m_TextMask = AddGameObject<Polygon2D>(2);
    m_TextMask->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, "asset\\texture\\black.png");
    m_TextMask->SetForceOpaque(true);
}

void StoryScene::CreateLoadingUI() {
    // 进度条背景
    m_LoadingBar = AddGameObject<Polygon2D>(3);
    m_LoadingBar->Init(SCREEN_WIDTH / 2 - 625.0f, SCREEN_HEIGHT - 65.0f,
        1250.0f, 40.0f, "asset\\texture\\marble.png");
    m_LoadingBar->SetColor(XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f));
    m_LoadingBar->SetScale(Vector3(1.0f, 1.0f, 1.0f));  

    // 进度条前景
    m_LoadingProgress = AddGameObject<Polygon2D>(3);
    m_LoadingProgress->Init(SCREEN_WIDTH / 2 - 625.0f, SCREEN_HEIGHT - 65.0f,
        1250.0f, 40.0f, "asset\\texture\\marble.png");
    //m_LoadingProgress->SetColor(XMFLOAT4(0.2f, 0.8f, 0.3f, 1.0f));
    m_LoadingProgress->SetVisibleWidth(0.0f);

    m_HintText = AddGameObject<Polygon2D>(4);
    m_HintText->Init(SCREEN_WIDTH / 2 -125.0f, SCREEN_HEIGHT - 65.0f,
        250.0f, 40.0f, "asset\\texture\\enter.png");
    m_HintText->SetScale(Vector3(0.0f, 0.0f, 0.0f));
}

void StoryScene::Update() {
    Scene::Update();

    float deltaTime = Manager::GetDeltaTime();
    m_Timer += deltaTime;

    if (m_TerrainLoadStarted) {
        UpdateProgressBar(deltaTime);
    }
    // ===== 故事状态机 =====
    switch (m_StoryState) {
    case StoryState::FirstImage:
        UpdateLineDisplay();

        if (!m_TerrainLoadStarted && m_Timer >= 5.0f) {
            StartTerrainPreload();
            m_TargetProgress = 0.5f; 
        }

        // 空格/鼠标跳过 或 时间到
        if (m_Timer >= m_FirstImageDuration ||
            Input::GetKeyTrigger(VK_SPACE) || Input::GetMouseTrigger(0)) {
            m_TargetProgress = 0.5f;
            AdvanceToNextImage();
        }
        break;

    case StoryState::SecondImage:
        UpdateLineDisplay();

        if (m_TerrainLoadStarted) {
            // 根据第二张图的播放进度，线性推进目标进度从 0.5 到 1.0
            float secondImageProgress = min(m_Timer / m_SecondImageDuration, 1.0f);
            m_TargetProgress = 0.5f + 0.5f * secondImageProgress;
        }

        if (m_Timer >= m_SecondImageDuration ||
            Input::GetKeyTrigger(VK_SPACE) || Input::GetMouseTrigger(0)) {
            m_TargetProgress = 1.0f;
            m_StoryState = StoryState::Complete;
            ShowCompletionPrompt();
        }
        break;

    case StoryState::Complete:

        m_TargetProgress = 1.0f;

        if (!m_TerrainLoadStarted) {
            StartTerrainPreload();
        }

        if (m_TerrainPreloader &&
            m_TerrainPreloader->GetState() == TerrainPreloader::LoadState::Completed) {

            m_HintBlinkTimer += deltaTime;

            // 正弦波呼吸效果（0.5秒一个周期）
            float alpha = 0.5f + 0.5f * sin(m_HintBlinkTimer * 4.0f);

            static float lastPrintTime = 0.0f;
            if (m_HintBlinkTimer - lastPrintTime > 0.5f) {
                lastPrintTime = m_HintBlinkTimer;
            }
            if (m_HintText) {
                m_HintText->SetColor(XMFLOAT4(1.0f, 1.0f, 1.0f, alpha));
            }
        }
        // 按ENTER进入游戏
        if (Input::GetKeyTrigger(VK_RETURN)) {
            if (m_TerrainPreloader &&
                m_TerrainPreloader->GetState() == TerrainPreloader::LoadState::Completed &&
                m_CurrentProgress >= 0.99f) {  

                Manager::SetPreloadedTerrainData(m_TerrainPreloader);
                Manager::SetScene<Game>();
            }
        }
        break;
    }

   
    
}
void StoryScene::Draw() {
    Scene::Draw();
}


void StoryScene::UpdateLineDisplay() {
    float progress = min(m_Timer / m_DisplayDuration, 1.0f);
    float maskScale = 1.0f - progress;

    if (m_TextMask) {
        float maskY = progress * SCREEN_HEIGHT;
        m_TextMask->SetPosition(Vector3(0.0f, maskY, 0.0f));
        m_TextMask->SetScale(Vector3(1.0f, maskScale, 1.0f));
    }

    if (progress >= 0.99f && m_TextMask) {
        m_TextMask->SetScale(Vector3(0.0f, 0.0f, 1.0f));
    }
}

void StoryScene::UpdateTerrainLoadProgress() {
    if (!m_TerrainPreloader) return;

    float progress = m_TerrainPreloader->GetProgress();
    auto state = m_TerrainPreloader->GetState();

    if (m_LoadingProgress) {
        float visibleWidth = progress * 1000.0f;  // 0% → 0px, 100% → 1000px
        m_LoadingProgress->SetVisibleWidth(visibleWidth);
    }

    

    // 完成
    if (state == TerrainPreloader::LoadState::Completed) {
        if (m_LoadingProgress) {
            m_LoadingProgress->SetVisibleWidth(1250.0f);
        }

     

        static bool completedPrinted = false;
        if (!completedPrinted) {
            completedPrinted = true;
        }
    }

   
}

void StoryScene::UpdateProgressBar(float deltaTime) {
    // 平滑插值到目标进度
    if (m_CurrentProgress < m_TargetProgress) {
        m_CurrentProgress += m_ProgressSpeed * deltaTime;

        // 不超过目标进度
        if (m_CurrentProgress > m_TargetProgress) {
            m_CurrentProgress = m_TargetProgress;
        }
    }

    if (m_LoadingProgress) {
        float visibleWidth = m_CurrentProgress * 1250.0f;
        m_LoadingProgress->SetVisibleWidth(visibleWidth);
    }

   
    if (m_TerrainPreloader) {
        float realProgress = m_TerrainPreloader->GetProgress();
        auto state = m_TerrainPreloader->GetState();

        // 完成时显示提示
        if (state == TerrainPreloader::LoadState::Completed) {
            static bool completedPrinted = false;
            if (!completedPrinted) {
                completedPrinted = true;
            }
        }

        // 失败处理
        if (state == TerrainPreloader::LoadState::Failed) {
            printf(" terraindate loadfail: %s\n", m_TerrainPreloader->GetErrorMessage().c_str());
        }
    }
}
void StoryScene::AdvanceToNextImage() {

    // 隐藏第一张
    if (m_FirstStoryImage) {
        m_FirstStoryImage->SetScale(Vector3(0.0f, 0.0f, 1.0f));
    }

    // 显示第二张
    if (m_SecondStoryImage) {
        m_SecondStoryImage->SetScale(Vector3(1.0f, 1.0f, 1.0f));
    }

    // 重置状态
    m_StoryState = StoryState::SecondImage;
    m_Timer = 0.0f;
    m_DisplayDuration = m_SecondImageDuration;
    m_MaxLines = 10;

    // 重置遮罩
    if (m_TextMask) {
        m_TextMask->SetPosition(Vector3(0.0f, 0.0f, 0.0f));
        m_TextMask->SetScale(Vector3(1.0f, 1.0f, 1.0f));
    }
}

void StoryScene::ShowCompletionPrompt() {

    if (m_TerrainPreloader &&
        m_TerrainPreloader->GetState() == TerrainPreloader::LoadState::Completed) {
    }
    // 移除文字遮罩
    if (m_TextMask) {
        m_TextMask->SetScale(Vector3(0.0f, 0.0f, 1.0f));
}
    if (m_HintText) {
    m_HintText->SetScale(Vector3(1.0f, 1.0f, 1.0f));
}
    }

// ===== 地形预加载函数 =====

void StoryScene::StartTerrainPreload() {

    if (m_TerrainPreloader) {
        m_TerrainPreloader->StartAsyncLoad();
        m_TerrainLoadStarted = true;
        m_ShowLoadingBar = true;

      
        if (m_LoadingProgress) {
            m_LoadingProgress->SetVisibleWidth(1.0f);
        }
    }
}