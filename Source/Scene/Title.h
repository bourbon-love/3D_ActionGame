#pragma once


#include "Scene\scene.h"

class Title :public Scene
{
private:

public:
	 static class Audio* m_TitleBgm;

	 void Init() override;
	 void Update()override;
	 void Uninit() override;
};