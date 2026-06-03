// ConeWarning.h
#pragma once
#include "AttackWarning.h"

class ConeWarning : public AttackWarning {
private:
    float m_Range;          // 扇形半径
    float m_Angle;          // 扇形角度（度数）
    float m_Direction;      // 朝向角度（度数）
    int m_Segments;

public:

    void Init() override;

    void SetRange(float range);

    void SetAngle(float angle);

    void SetDirection(float direction);

    void GenerateMesh() override;
};