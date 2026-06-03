#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include "FrameWork\audio.h"
#include "FrameWork\game.h"
#include "FrameWork\camera.h"
#include "FrameWork\player.h"
#include "Enemy\enemy.h"
#include "FrameWork\polygon.h"
#include "FrameWork\input.h"
#include "Scene\SplashScene.h"
#include "Scene\title.h"
#include "FrameWork\particle.h"
#include "Scene\result.h"
#include "UI\score.h"
#include <time.h>
#include "TerrainOBJ\skyDome.h"
#include "TerrainOBJ\shadow.h"
#include "UI\life.h"
#include "UI\healthBar.h"
#include "FrameWork\GameManager.h"
#include "MapFramework\Terrain.h"
#include "Sword\SwordAura.h"
#include "MapFramework\AreaManager.h"
#include "MapFramework\meshField.h"
#include "TerrainOBJ\pickItem.h"
#include "TerrainOBJ\tree.h"
#include "TerrainOBJ\rock.h"
#include "MapFramework\AreaWall.h"
#include "TerrainOBJ\wave.h"
#include "TerrainOBJ\TestObject.h"
#include "TerrainOBJ\ShadowVolume.h"
#include "TerrainOBJ\TreeInstance.h"
#include "TerrainOBJ\MonkeyFace.h"
#include "Sword\SwordCursor.h"
#include "Combat\HitPause.h"
#include "Combat\CameraShake.h"
#include "UI\Interface.h"

void Game::Init()
{
    Scene::Init();
    InitCollisionSystem();
    Score::Reset();
    srand(static_cast<unsigned>(time(nullptr)));

    printf("\n========== Scene Initialization Started ==========\n");

    // === 1. 地形系统 ===
    Sky* sky = AddGameObject<Sky>(1);
    sky->SetPosition({ -102.17f, 0.73f, 110.04f });
    sky->SetScale({ 500.0f,500.0f,500.0f });

    Terrain* terrain = AddGameObject<Terrain>(1);

    if (Manager::HasPreloadedTerrain()) {

        BinaryTerrainData data;
        if (Manager::GetCachedTerrainData(data)) {
            terrain->InitFromPreloadedData(data);  
        }
        else {
            terrain->Init();  // fallback
        }
    }
    else {
        terrain->Init();
    }
    terrain->SetScale({ 1.0f, 1.0f, 1.0f });
    terrain->CenterAtOrigin();
    terrain->Update();
    
    float centerHeight = terrain->GetHeightAt(0.0f, 0.0f);

    // === 2. 相机系统 ===
    auto camera = AddGameObject<Camera>(0);
    camera->SetPosition({
        0.0f,
        centerHeight + 500.0f,
        -3000.0f
        });
    camera->SetTarget({ 0.0f, centerHeight, 0.0f });

    CameraShake* m_CameraShake = AddGameObject<CameraShake>(0);

    HitPause* m_HitPause = AddGameObject<HitPause>(0);

    Wave* wave = AddGameObject<Wave>(2);
    wave->SetPosition({ -102.17f, 0.73f, 110.04f });
    wave->SetScale({ 8.0f,1.0f,8.0f });

   

    //AddGameObject<TestObject>(1)->SetPosition({ -102.17f, 6.73f, 110.04f });
   
    //AddGameObject<MeshField>(1)->SetPosition({ -102.17f, 16.73f, 110.04f });
    //AddGameObject<ShadowVolume>(1)->SetPosition({-140.0,centerHeight-0.5f,110.0f });
    //AddGameObject<TreeInstance>(1)->SetPosition({ 0.0,centerHeight + 0.5f,0.0f });
    // === 3. UI===
    //AddGameObject<Interface>(3);
    //AddGameObject<Score>(4)->SetPosition({ SCREEN_WIDTH * 0.4f, 0.0f, 0.0f });
    //AddGameObject<LIFE>(4)->SetPosition({ SCREEN_WIDTH * 0.1f, 0.0f, 0.0f });

    // === 4. 音效系统 ===
    m_Bgm = new Audio();
    m_Bgm->Load("asset\\audio\\bgm.wav");

    
    // === 6. 启动游戏管理器===
    m_GameManager = AddGameObject<GameManager>(0);

    printf("========== Scene Initialization Complete ==========\n\n");
}

void Game::Uninit()
{
    Manager::ClearPreloadedTerrainData();
    m_Bgm->Uninit();
    delete m_Bgm;
    Scene::Uninit();
}

void Game::Update()
{
    Scene::Update();

    if (Input::GetKeyTrigger(VK_RETURN))
    {
        Manager::SetScene<Result>();
    }
}

