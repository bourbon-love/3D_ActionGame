#pragma once

#include "Scene\scene.h"


class Game : public Scene
{
public:

	 void Init() override;
	 void Uninit() override;
	 void  Update() override;
private:
	class Audio* m_Bgm;
	class GameManager* m_GameManager;
};

