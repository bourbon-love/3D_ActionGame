#pragma once
#include "FrameWork\gameObject.h"

class HitPause : public GameObject {
private:
    bool m_IsPaused;
    float m_PauseTimer;
    float m_PauseDuration;
    float m_TimeScale;          // 时间缩放（0.0 = 完全停止，1.0 = 正常）

    // 选择性暂停标记
    bool m_PausePlayer;
    bool m_PauseEnemies;
    bool m_PauseProjectiles;

public:
    HitPause();
    ~HitPause();

    void Init() override;
    void Update() override;
    void Draw() override {}
    void Release() override;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 触发暂停
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    // 标准暂停（完全冻结）
    void TriggerPause(float duration);

    // 慢动作暂停（时间减慢但不完全停止）
    void TriggerSlowMotion(float duration, float timeScale = 0.3f);

    // 取消暂停
    void CancelPause();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 状态查询
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool IsPaused() const { return m_IsPaused; }
    float GetTimeScale() const { return m_TimeScale; }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 配置选择性暂停
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    void SetPausePlayer(bool pause) { m_PausePlayer = pause; }
    void SetPauseEnemies(bool pause) { m_PauseEnemies = pause; }
    void SetPauseProjectiles(bool pause) { m_PauseProjectiles = pause; }
};
