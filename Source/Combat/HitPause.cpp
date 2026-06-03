#include "Combat\HitPause.h"
#include "FrameWork\manager.h"
#include <stdio.h>

HitPause::HitPause() {
    m_IsPaused = false;
    m_PauseTimer = 0.0f;
    m_PauseDuration = 0.0f;
    m_TimeScale = 1.0f;
    m_PausePlayer = false;
    m_PauseEnemies = true;
    m_PauseProjectiles = true;
}

HitPause::~HitPause() {
}

void HitPause::Init() {
    printf(" HitPause system initialized\n");
}

void HitPause::Update() {
    if (!m_IsPaused) {
        Manager::SetTimeScale(1.0f);
        return;
    }

    Manager::SetTimeScale(0.0f);

    float realDeltaTime = Manager::GetRealDeltaTime();

    m_PauseTimer -= realDeltaTime;

    static int debugCounter = 0;
    if (++debugCounter % 5 == 0) {  // 每5帧输出一次
        printf(" PAUSED: %.3fs remaining, timeScale=%.2f\n",
            m_PauseTimer, Manager::GetTimeScale());
    }

    if (m_PauseTimer <= 0.0f) {
        CancelPause();
    }
}
void HitPause::Release() {
    CancelPause();
}

void HitPause::TriggerPause(float duration) {
    m_IsPaused = true;
    m_PauseTimer = duration;
    m_PauseDuration = duration;
    m_TimeScale = 0.0f;

    Manager::SetTimeScale(0.0f);

    printf(" Hit pause triggered: %.3fs (freezing time)\n", duration);
}

void HitPause::TriggerSlowMotion(float duration, float timeScale) {
    m_IsPaused = true;
    m_PauseTimer = duration;
    m_PauseDuration = duration;
    m_TimeScale = timeScale;  // 部分减速

    printf(" Slow motion: %.3fs, scale=%.2f\n", duration, timeScale);
}

void HitPause::CancelPause() {
    m_IsPaused = false;
    m_PauseTimer = 0.0f;
    m_TimeScale = 1.0f;

    Manager::SetTimeScale(1.0f);

    printf(" Pause ended, time restored\n");
}