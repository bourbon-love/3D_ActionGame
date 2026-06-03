// ========== ElementDisplay.h - 环状布局版本 ==========
#pragma once
#include "FrameWork\gameObject.h"
#include "ElementIcon.h"
#include <array>

class ElementDisplay : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    // 设置当前激活的元素
    void SetActiveElement(ElementType type);

    // 获取当前元素
    ElementType GetActiveElement() const { return m_ActiveElement; }

    // 显示/隐藏
    void SetVisible(bool visible);

private:
    void UpdateIconPositions(float deltaTime);
    float GetTargetAngle(int iconIndex) const;

    std::array<ElementIcon*, 5> m_Icons;  // 5个元素图标

    // 当前角度（用于平滑过渡）
    std::array<float, 5> m_CurrentAngles;   // 当前角度
    std::array<float, 5> m_TargetAngles;    // 目标角度
    std::array<float, 5> m_CurrentSizes;    // 当前大小
    std::array<float, 5> m_TargetSizes;     // 目标大小

    ElementType m_ActiveElement;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 环状布局配置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static constexpr float CENTER_X_OFFSET = 150.0f;  // 中心点距右边
    static constexpr float CENTER_Y_OFFSET = 150.0f;  // 中心点距底部
    static constexpr float RING_RADIUS = 80.0f;       // 圆环半径

    static constexpr float FRONT_SIZE = 70.0f;        // 前方图标大小
    static constexpr float BACK_SIZE = 45.0f;         // 后方图标大小

    static constexpr float ROTATION_SPEED = 8.0f;     // 旋转速度（弧度/秒）
    static constexpr float SIZE_CHANGE_SPEED = 5.0f;  // 大小变化速度

    static constexpr float FRONT_ANGLE = 0.0f;        // 前方角度（0度 = 正前方）
};