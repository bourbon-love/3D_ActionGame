#include "Combat\CameraShake.h"
#include "FrameWork\camera.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <cmath>

CameraShake::CameraShake() {
    m_IsShaking = false;
    m_ShakeTimer = 0.0f;
    m_NoiseTime = 0.0f;
    m_ShakeOffset = Vector3::Zero();
}

CameraShake::~CameraShake() {
}

void CameraShake::Init() {
}

void CameraShake::Update() {
    if (!m_IsShaking) {
        // 确保震动停止时清零
        if (m_ShakeOffset.length() > 0.01f) {
            m_ShakeOffset = Vector3::Zero();
            Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
            if (camera) {
                camera->ApplyShakeOffset(Vector3::Zero());
            }
        }
        return;
    }

    float deltaTime = Manager::GetDeltaTime();

    // 更新计时器
    m_ShakeTimer -= deltaTime;
    if (m_ShakeTimer <= 0.0f) {
        m_IsShaking = false;
        m_ShakeOffset = Vector3::Zero();

        Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
        if (camera) {
            camera->ApplyShakeOffset(Vector3::Zero());
        }
        return;
    }

    // 更新噪声时间
    m_NoiseTime += deltaTime * 20.0f;

    // 计算震动偏移
    m_ShakeOffset = CalculateShakeOffset();

    // 应用到相机
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    if (camera) {
        camera->ApplyShakeOffset(m_ShakeOffset);
    }
}

void CameraShake::Release() {
    m_IsShaking = false;
    m_ShakeOffset = Vector3::Zero();
}

void CameraShake::TriggerShake() {
    m_IsShaking = true;
    m_ShakeTimer = 0.2f;  // 固定0.2秒
}

Vector3 CameraShake::CalculateShakeOffset() {
    // 计算强度（随时间衰减）
    float intensity = m_ShakeTimer / 0.2f;  // 0.2秒是持续时间
    intensity *= 0.5f;  // 整体强度调节

    // 使用噪声生成随机偏移
    float offsetX = PerlinNoise(m_NoiseTime) * intensity * 2.0f;
    float offsetY = PerlinNoise(m_NoiseTime + 100.0f) * intensity * 1.5f;
    float offsetZ = PerlinNoise(m_NoiseTime + 200.0f) * intensity * 0.5f;

    return Vector3(offsetX, offsetY, offsetZ);
}

float CameraShake::PerlinNoise(float x) {
    int xi = (int)x;
    float xf = x - xi;

    float u = xf * xf * (3.0f - 2.0f * xf);

    float a = sinf((float)xi * 12.9898f) * 43758.5453f;
    float b = sinf((float)(xi + 1) * 12.9898f) * 43758.5453f;

    a = a - floorf(a);
    b = b - floorf(b);

    a = a * 2.0f - 1.0f;
    b = b * 2.0f - 1.0f;

    return a * (1.0f - u) + b * u;
}