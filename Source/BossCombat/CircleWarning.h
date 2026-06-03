// CircleWarning.h
#pragma once
#include "AttackWarning.h"

class CircleWarning : public AttackWarning {
private:
    float m_Radius;
    float m_InnerRadius;    // 内圈半径（空心效果）
    int m_Segments;         // 圆形分段数（越多越圆滑）

public:

    void Init() override;

    void SetRadius(float radius);

    void SetInnerRadius(float innerRadius);

    void GenerateMesh() override;
};