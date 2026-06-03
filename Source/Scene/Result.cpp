#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\renderer.h"
#include  "scene.h"
#include  "FrameWork\input.h"
#include "FrameWork\polygon.h"
#include "Scene\title.h"
#include "FrameWork\game.h"
#include "Scene\result.h"
#include "UI\score.h"

void Result::Init()
{

	AddGameObject<Polygon2D>(2)->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
		"asset\\texture\\result.png");
	//AddGameObject<Score>(2)->SetPosition({ SCREEN_WIDTH * 0.4f,0.0f,0.0f });
}

void Result::Update()
{

	Scene::Update();

	if (Input::GetKeyTrigger(VK_RETURN))
	{
		Manager::SetScene<Title>();
	}
}
