#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\input.h"
#include "FrameWork\polygon.h"
#include "Scene\title.h"
#include "FrameWork\game.h"
#include "StoryScene.h"
#include "FrameWork\particle.h"
#include "Sword\SwordCursor.h"
#include "TitleController.h"
#include "FrameWork\camera.h"
#include "TitleBackGround.h"
#include "FrameWork\audio.h"
#include <FrameWork/PolygonFilter.h>


Audio* Title::m_TitleBgm = nullptr;

void Title::Init()
{
    Scene::Init();
    printf("===== Title Scene Init Start =====\n");
    m_TitleBgm = new Audio();
    m_TitleBgm->Load("asset\\audio\\TitleBgm1.wav");
    m_TitleBgm->Play(true);
	m_TitleBgm->SetVolume(0.1f);

    // Camera
    Camera* camera = AddGameObject<Camera>(0);
    camera->SetOrthographic2D();
    camera->SetPosition(Vector3(0.0f, 0.0f, -20.0f));
    camera->SetTarget(Vector3(0.0f, 0.0f, 0.0f));

    // Background
    TitleBackground* background = AddGameObject<TitleBackground>(0);
    background->Init(20.0f, 15.0f, "asset\\texture\\title.png");
    background->SetPosition(Vector3(0.0f, 0.0f, -15.0f));

    // Particles
    Particle* snowParticle = AddGameObject<Particle>(1);
    Particle* effectParticle = AddGameObject<Particle>(1);

    Polygon2D* startButton = AddGameObject<Polygon2D>(4);
    startButton->Init(0.0f, 0.0f, 360.0f, 80.2f, "asset\\texture\\shadow.png");
    startButton->SetColor(XMFLOAT4(1.0f, 1.0f, 1.0f, 0.0f));

    //PolygonFilter* polygonFilter = AddGameObject<PolygonFilter>(2);
    //polygonFilter->Init(0, 0, 200.0, 100.0, "asset\\texture\\title.png");

    float buttonX = SCREEN_WIDTH * 0.5f;
    float buttonY = SCREEN_HEIGHT * 0.825f;

    startButton->SetPosition(Vector3(466, 604, 0.0f));


    // Controller
    TitleController* controller = AddGameObject<TitleController>(0);

    controller->SetButtonBounds(
        Vector3(buttonX, buttonY, 0.0f),     // 中心位置
        Vector3(360.0f, 80.2f, 0.0f)         // 尺寸
    );
    SwordCursor* cursor = GetSwordCursor();
    if (cursor) {
        cursor->EnableAutoFly(true);
        cursor->SetSnowParticle(snowParticle);
    }

}
void Title::Uninit()
{
    SwordCursor* cursor = GetSwordCursor();
    if (cursor) {
        cursor->EnableAutoFly(false);
    }
   
    Scene::Uninit();
}

void Title::Update()
{
    Scene::Update();

    
    if (Input::GetKeyTrigger(VK_RETURN)) {
        Manager::SetScene<StoryScene>();
    }
}