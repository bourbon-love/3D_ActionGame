// ========== CameraShake.h - 极简版（Demo用）==========
#pragma once
#include "FrameWork\gameObject.h"
#include "FrameWork\vector3.h"

class CameraShake : public GameObject {
private:
    bool m_IsShaking;
    float m_ShakeTimer;
    Vector3 m_ShakeOffset;
    float m_NoiseTime;

public:
    CameraShake();
    ~CameraShake();

    void Init() override;
    void Update() override;
    void Draw() override {}
    void Release() override;

    void TriggerShake();

    // 状态查询
    bool IsShaking() const { return m_IsShaking; }

private:
    Vector3 CalculateShakeOffset();
    float PerlinNoise(float x);
};