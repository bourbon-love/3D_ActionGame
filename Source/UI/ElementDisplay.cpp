// ========== ElementDisplay.cpp - 环状布局版本 ==========
#include "ElementDisplay.h"
#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void ElementDisplay::Init() {
    m_ActiveElement = ElementType::METAL;  

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 创建5个元素图标
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    for (int i = 0; i < 5; i++) {
        m_Icons[i] = Manager::GetScene()->AddGameObject<ElementIcon>(4);
        m_Icons[i]->SetElementType(static_cast<ElementType>(i));
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 初始化角度（均匀分布在圆周上）
    // 圆环布局：5个图标，间隔72度（360/5）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float angleStep = (2.0f * M_PI) / 5.0f;  // 72度
    float angleOffset = M_PI;

    for (int i = 0; i < 5; i++) {
        // 计算每个图标的初始角度
        // 金(0)在前方，木(1)在右后，水(2)在右，火(3)在左，土(4)在左后
        float angle = angleStep * i + angleOffset;
        m_CurrentAngles[i] = angle;
        m_TargetAngles[i] = angle;

        // 第一个图标（当前激活）最大
        if (i == 0) {
            m_CurrentSizes[i] = FRONT_SIZE;
            m_TargetSizes[i] = FRONT_SIZE;
            m_Icons[i]->SetActive(true);
        }
        else {
            m_CurrentSizes[i] = BACK_SIZE;
            m_TargetSizes[i] = BACK_SIZE;
            m_Icons[i]->SetActive(false);
        }
    }

}

void ElementDisplay::Draw() {
    // ElementIcon会自己绘制
}

void ElementDisplay::Update() {
    float deltaTime = Manager::GetDeltaTime();

    // 更新所有图标的位置和大小（平滑过渡）
    UpdateIconPositions(deltaTime);
}


// ========== ElementDisplay.cpp - UpdateIconPositions()  ==========

void ElementDisplay::UpdateIconPositions(float deltaTime) {
    float centerX = SCREEN_WIDTH - CENTER_X_OFFSET;
    float centerY = SCREEN_HEIGHT - CENTER_Y_OFFSET;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 找到当前应该在最前方（左侧180度）的图标
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    int frontIconIndex = -1;
    float minAngleDiff = FLT_MAX;

    for (int i = 0; i < 5; i++) {
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 角度插值
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        float angleDiff = m_TargetAngles[i] - m_CurrentAngles[i];

        if (angleDiff > M_PI) angleDiff -= 2.0f * M_PI;
        if (angleDiff < -M_PI) angleDiff += 2.0f * M_PI;

        if (fabs(angleDiff) > 0.01f) {
            m_CurrentAngles[i] += angleDiff * ROTATION_SPEED * deltaTime;
        }
        else {
            m_CurrentAngles[i] = m_TargetAngles[i];
        }

        // 标准化角度
        while (m_CurrentAngles[i] < 0) m_CurrentAngles[i] += 2.0f * M_PI;
        while (m_CurrentAngles[i] >= 2.0f * M_PI) m_CurrentAngles[i] -= 2.0f * M_PI;

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 找到最接近180度（左侧）的图标
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        float angleFromLeft = fabs(m_CurrentAngles[i] - M_PI);
        if (angleFromLeft > M_PI) {
            angleFromLeft = 2.0f * M_PI - angleFromLeft;
        }

        if (angleFromLeft < minAngleDiff) {
            minAngleDiff = angleFromLeft;
            frontIconIndex = i;
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新所有图标
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    for (int i = 0; i < 5; i++) {
        // 大小插值
        float sizeDiff = m_TargetSizes[i] - m_CurrentSizes[i];
        if (fabs(sizeDiff) > 0.5f) {
            m_CurrentSizes[i] += sizeDiff * SIZE_CHANGE_SPEED * deltaTime;
        }
        else {
            m_CurrentSizes[i] = m_TargetSizes[i];
        }

        // 深度计算
        float angleFromLeft = fabs(m_CurrentAngles[i] - M_PI);
        if (angleFromLeft > M_PI) {
            angleFromLeft = 2.0f * M_PI - angleFromLeft;
        }
        float depth = 1.0f - (angleFromLeft / M_PI);

        // 位置计算
        float angle = m_CurrentAngles[i];
        float radius = RING_RADIUS * (0.7f + 0.3f * depth);

        float x = centerX + cos(angle) * radius;
        float y = centerY + sin(angle) * radius * 0.5f;

        x -= m_CurrentSizes[i] / 2.0f;
        y -= m_CurrentSizes[i] / 2.0f;

        m_Icons[i]->SetScreenPosition(x, y);
        m_Icons[i]->SetSize(m_CurrentSizes[i]);

        bool isAtFront = (i == frontIconIndex);
        bool isCorrectElement = (m_Icons[i]->GetElementType() == m_ActiveElement);

        m_Icons[i]->SetActive(isAtFront && isCorrectElement);
    }

    static int debugCounter = 0;
    if (++debugCounter % 120 == 0) {
        const char* names[] = { "金", "木", "水", "火", "土" };


        for (int i = 0; i < 5; i++) {
            float angleDeg = m_CurrentAngles[i] * 180.0f / M_PI;
            float angleFromLeft = fabs(m_CurrentAngles[i] - M_PI) * 180.0f / M_PI;
            bool isActive = m_Icons[i]->GetActive();

        }
    }
}
void ElementDisplay::Release() {
    // ElementIcon会由Scene自动释放
}


void ElementDisplay::SetActiveElement(ElementType type) {
    if (m_ActiveElement == type) return;

    ElementType oldElement = m_ActiveElement;
    m_ActiveElement = type;

    int oldIndex = static_cast<int>(oldElement);
    int newIndex = static_cast<int>(type);

    const char* names[] = { "金", "木", "水", "火", "土" };


    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 计算旋转角度差
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float angleStep = (2.0f * M_PI) / 5.0f;
    int indexDiff = newIndex - oldIndex;

    if (indexDiff > 2) indexDiff -= 5;
    if (indexDiff < -2) indexDiff += 5;

    float rotationAmount = -angleStep * indexDiff;

    for (int i = 0; i < 5; i++) {
        m_CurrentAngles[i] = m_TargetAngles[i];
    }

    


    for (int i = 0; i < 5; i++) {
        //  现在用的是已经同步的 m_CurrentAngles
        m_TargetAngles[i] = m_CurrentAngles[i] + rotationAmount;

        while (m_TargetAngles[i] < 0) m_TargetAngles[i] += 2.0f * M_PI;
        while (m_TargetAngles[i] >= 2.0f * M_PI) m_TargetAngles[i] -= 2.0f * M_PI;

        // 计算旋转后距离180度的距离
        float angleFromLeft = fabs(m_TargetAngles[i] - M_PI);
        if (angleFromLeft > M_PI) {
            angleFromLeft = 2.0f * M_PI - angleFromLeft;
        }

        ElementType iconElement = m_Icons[i]->GetElementType();
        bool willBeAtFront = (angleFromLeft < 0.2f);
        bool isNewActiveElement = (iconElement == type);


        if (willBeAtFront && isNewActiveElement) {
            m_TargetSizes[i] = FRONT_SIZE;
            m_CurrentSizes[i] = FRONT_SIZE;  
        }
        else if (willBeAtFront) {
            m_TargetSizes[i] = BACK_SIZE;
            m_CurrentSizes[i] = BACK_SIZE;  
        }
        else if (isNewActiveElement) {
            m_TargetSizes[i] = BACK_SIZE;
            m_CurrentSizes[i] = BACK_SIZE;  
        }
        else {
            m_TargetSizes[i] = BACK_SIZE;
            m_CurrentSizes[i] = BACK_SIZE;  
        }
    }

    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
}
void ElementDisplay::SetVisible(bool visible) {
    for (auto* icon : m_Icons) {
        icon->SetVisible(visible);
    }
}