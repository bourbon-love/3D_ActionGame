// titleController.h
#pragma once
#include "FrameWork\gameObject.h"
#include "FrameWork\vector3.h"

class TitleController : public GameObject
{
private:
    Vector3 m_ButtonPosition;       // 按钮中心（屏幕坐标）
    Vector3 m_ButtonSize;           // 按钮大小
    bool m_IsHoveringButton;        // 是否悬停在按钮上

    Vector3 m_LastMousePos;
    bool m_MouseMoved;


    // 粒子和光标引用
    class Particle* m_SnowParticle;
    class Particle* m_EffectParticle;
    class SwordCursor* m_SwordCursor;

    bool IsMouseOverButton(float mouseX, float mouseY);  

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release();

    // 设置按钮边界
    void SetButtonBounds(const Vector3& center, const Vector3& size);
};