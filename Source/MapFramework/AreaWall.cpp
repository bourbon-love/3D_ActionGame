// AreaWall.cpp
#include "MapFramework\AreaWall.h"  
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\renderer.h"
#include <cmath>

void AreaWall::Init() {
    // 调用父类 Wave::Init()
    Wave::Init();

    // 墙体初始化
    m_State = WallState::CLOSED;
    SetOpacity(1.0f);  

}

void AreaWall::InitWall(Vector3 start, Vector3 end, float height) {
    // 先调用基础初始化
    Init();

    // 墙体特定初始化
    m_StartPoint = start;
    m_EndPoint = end;
    m_Height = height;

    // 计算中心点
    m_Center.x = (start.x + end.x) * 0.5f;
    m_Center.y = (start.y + end.y) * 0.5f + height * 0.5f;
    m_Center.z = (start.z + end.z) * 0.5f;

    // 计算长度
    float dx = end.x - start.x;
    float dz = end.z - start.z;
    m_Length = sqrtf(dx * dx + dz * dz);

    // 计算朝向角度
    float angleY = atan2f(dx, dz);


    SetPosition(m_Center);
    SetRotation({
        XM_PI / 2.0f,  
        angleY,         
        0.0f
        });
    SetScale({
        m_Length / 100.0f,
        m_Height / 100.0f,
        1.0f
        });

    m_State = WallState::CLOSED;
    SetOpacity(1.0f);

}

void AreaWall::Update() {

    //  处理渐隐动画
    switch (m_State) {
    case WallState::CLOSED:
        SetOpacity(1.0f);
        break;

    case WallState::OPENING:
    {
        float currentOpacity = GetOpacity();
        currentOpacity -= 0.015f;

        if (currentOpacity <= 0.0f) {
            SetOpacity(0.0f);
            m_State = WallState::OPEN;

            //SetDestroy();
        }
        else {
            SetOpacity(currentOpacity);
        }
    }
    break;

    case WallState::OPEN:
        SetOpacity(0.0f);
        break;
    case WallState::CLOSING:
    
        float currentOpacity = GetOpacity();
        currentOpacity += 0.015f;  

        if (currentOpacity >= 1.0f) {
            SetOpacity(1.0f);
            m_State = WallState::CLOSED;
        }
        else {
            SetOpacity(currentOpacity);
        }
    break;
    }
    
}



void AreaWall::Draw() {
    //  调用父类 Wave::Draw()
    if (GetOpacity() <= 0.01f) {
        return;
    }

    Wave::Draw();
}

void AreaWall::Release() {
    //  调用父类 Wave::Release()
    Wave::Release();
}

void AreaWall::Open() {
    if (m_State == WallState::OPEN || m_State == WallState::OPENING) {
        return;
    }

    m_State = WallState::OPENING;
}

void AreaWall::Close() {
    if (m_State == WallState::CLOSED || m_State == WallState::CLOSING) {
        return;
    }

    m_State = WallState::CLOSING;
}

bool AreaWall::IsBlocking(const Vector3& position) const {
    if (m_State == WallState::OPEN) {
        return false;
    }

    // 点到线段的距离判断
    float dx = m_EndPoint.x - m_StartPoint.x;
    float dz = m_EndPoint.z - m_StartPoint.z;
    float wallLengthSq = dx * dx + dz * dz;

    if (wallLengthSq < 0.001f) return false;

    float px = position.x - m_StartPoint.x;
    float pz = position.z - m_StartPoint.z;

    float t = (px * dx + pz * dz) / wallLengthSq;
    t = fmaxf(0.0f, fminf(1.0f, t));

    float closestX = m_StartPoint.x + t * dx;
    float closestZ = m_StartPoint.z + t * dz;

    float distX = position.x - closestX;
    float distZ = position.z - closestZ;
    float distance = sqrtf(distX * distX + distZ * distZ);

    float blockDistance = 1.0f;
    bool inHeightRange = (position.y >= m_StartPoint.y &&
        position.y <= m_StartPoint.y + m_Height);

    return (distance < blockDistance) && inHeightRange;
}