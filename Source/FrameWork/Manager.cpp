// ========== manager.cpp  ==========
#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\input.h"
#include "Scene\scene.h"
#include "FrameWork\game.h"
#include "Scene\title.h"
#include "FrameWork\audio.h"
#include "MapFramework\TerrainPreloader.h" 
#include "Scene\FadeManager.h"
#include "Scene\SplashScene.h"

//静态成员
Scene* Manager::m_Scene = nullptr;
Scene* Manager::m_NextScene = nullptr;
float Manager::s_DeltaTime = 0.016f;
LARGE_INTEGER Manager::s_LastTime = {};
LARGE_INTEGER Manager::s_Frequency = {};
bool Manager::s_TimeInitialized = false;
FadeManager* Manager::m_FadeManager = nullptr;
float Manager::s_TimeScale = 1.0f;
TerrainPreloader* Manager::s_TerrainPreloader = nullptr;
BinaryTerrainData* Manager::s_CachedTerrainData = nullptr;

void Manager::Init() {
    Renderer::Init();
    Input::Init();
    Audio::InitMaster();


    m_FadeManager = new FadeManager();
    m_FadeManager->Init();

    m_Scene = new SplashScene("asset\\texture\\studio.png", 2.0f);
    m_Scene->Init();    QueryPerformanceFrequency(&s_Frequency);
    QueryPerformanceCounter(&s_LastTime);
    s_TimeInitialized = true;
    s_DeltaTime = 0.016f;
    ShowCursor(FALSE);

}
void Manager::Uninit() {
    //清理预加载数据
    ClearPreloadedTerrainData();

    if (m_Scene) {
        m_Scene->Uninit();
        delete m_Scene;
        m_Scene = nullptr;
    }   
    if (m_FadeManager) {
        m_FadeManager->Release();
        delete m_FadeManager;
        m_FadeManager = nullptr;
    }
    Audio::UninitMaster();
    Renderer::Uninit();
    Input::Uninit();
    ShowCursor(TRUE);
}

void Manager::Update() {
    if (s_TimeInitialized) {
        LARGE_INTEGER currentTime;
        QueryPerformanceCounter(&currentTime);
        s_DeltaTime = (float)(currentTime.QuadPart - s_LastTime.QuadPart) /
            (float)s_Frequency.QuadPart;
        if (s_DeltaTime > 0.1f) {
            s_DeltaTime = 0.016f;
        }
        s_LastTime = currentTime;
    }

    Input::Update();

    if (m_Scene) {
        m_Scene->Update();
    }

    if (m_FadeManager) {
        m_FadeManager->Update();
    }
}
void Manager::Draw() {

    Renderer::Begin();

    if (m_Scene) {
        m_Scene->Draw();
    }
    if (m_FadeManager) {
        m_FadeManager->Draw();
    }



    Renderer::End();

    if (m_NextScene != nullptr)
    {
        if (m_Scene) {
            m_Scene->Uninit();
            delete m_Scene;
        }
        m_Scene = m_NextScene;
        m_Scene->Init();
        m_NextScene = nullptr;
    }
}


float Manager::GetDeltaTime()
{
    return s_DeltaTime * s_TimeScale;
}

void Manager::SetPreloadedTerrainData(TerrainPreloader* preloader) {
    if (!preloader) {
        printf(" Manager::SetPreloadedTerrainData - preloader is null\n");
        return;
    }

    // 检查加载状态
    if (preloader->GetState() != TerrainPreloader::LoadState::Completed) {
        return;
    }

    s_TerrainPreloader = preloader;

    // 立即缓存数据到Manager
    if (!s_CachedTerrainData) {
        s_CachedTerrainData = new BinaryTerrainData();
    }

    if (preloader->GetTerrainData(*s_CachedTerrainData)) {
        printf(" Manager: CachedTerrainData (%d top, %d trigel)\n",
            (int)s_CachedTerrainData->vertices.size(),
            (int)s_CachedTerrainData->indices.size() / 3);
    }
    else {
        printf(" Manager: CachedTerrainData fail\n");
        delete s_CachedTerrainData;
        s_CachedTerrainData = nullptr;
    }
}

bool Manager::GetCachedTerrainData(BinaryTerrainData& outData) {
    if (!s_CachedTerrainData) {
        printf(" Manager: no Cached Terrain Data\n");
        return false;
    }

    outData = *s_CachedTerrainData;
    printf(" Manager: reture Cached TerrainData\n");
    return true;
}

bool Manager::HasPreloadedTerrain() {
    return s_CachedTerrainData != nullptr;
}

void Manager::ClearPreloadedTerrainData() {
    if (s_CachedTerrainData) {
        printf(" Manager: release CachedTerrainData\n");
        delete s_CachedTerrainData;
        s_CachedTerrainData = nullptr;
    }

    s_TerrainPreloader = nullptr;
}

