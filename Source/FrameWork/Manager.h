// ========== manager.h  ==========
#pragma once
#include <windows.h>
#include "Scene\FadeManager.h"

// 前向声明
class TerrainPreloader;
struct BinaryTerrainData;
class Scene;

class Manager
{
private:
	static  Scene* m_Scene;
	static  Scene* m_NextScene;
	static FadeManager* m_FadeManager;

	static float s_DeltaTime;
	static LARGE_INTEGER s_LastTime;
	static LARGE_INTEGER s_Frequency;
	static bool s_TimeInitialized;
    static float s_TimeScale;
	// 预加载地形数据存储
	static TerrainPreloader* s_TerrainPreloader;
	static BinaryTerrainData* s_CachedTerrainData;

public:
	static void Init();			//初期化
	static void Uninit();		//終了
	static void Update();		//更新
	static void Draw();			//描画

	static Scene* GetScene() { return m_Scene; }
	static void SetDeltaTime(float deltaTime) { s_DeltaTime = deltaTime; }
    static float GetDeltaTime();

	//  预加载地形数据管理
	static void SetPreloadedTerrainData(TerrainPreloader* preloader);
	static bool GetCachedTerrainData(BinaryTerrainData& outData);
	static bool HasPreloadedTerrain();
	static void ClearPreloadedTerrainData();

    static void SetTimeScale(float scale) { s_TimeScale = scale; }
    static float GetTimeScale() { return s_TimeScale; }
    static float GetRealDeltaTime() { return s_DeltaTime; }
    static FadeManager* GetFadeManager() { return m_FadeManager; }
	template <typename T>
	static void SetScene();
};

#include "Scene\scene.h"

template <typename T>
static void Manager::SetScene() {
    printf(" SetScene called for %s\n", typeid(T).name());

    if (Manager::m_FadeManager) {
        bool isFading = Manager::m_FadeManager->IsFading();
        printf("   FadeManager IsFading=%d, State=%d\n",
            isFading,
            (int)Manager::m_FadeManager->GetState());

        if (!isFading) {
            printf("    Starting fade transition\n");

            static bool transitionInProgress = false;

            if (transitionInProgress) {
                printf("    Transition already in progress, ignoring\n");
                return;
            }

            transitionInProgress = true;

            Manager::m_FadeManager->StartFadeOutIn(
                1.5f, 0.3f,
                []() {
                    printf(" Middle callback: switching scene\n");

                    if (Manager::m_Scene) {
                        Manager::m_Scene->Uninit();
                        delete Manager::m_Scene;
                        Manager::m_Scene = nullptr;
                    }

                    Manager::m_Scene = new T();
                    Manager::m_Scene->Init();

                    printf(" Scene created: %s\n", typeid(T).name());
                },
                []() {
                    printf(" Fade transition complete\n");
                    transitionInProgress = false;  
                }
            );
        }
        else {
            printf("    Already fading, skipping\n");
        }
    }
    else {
        printf("    No FadeManager!\n");
    }
}