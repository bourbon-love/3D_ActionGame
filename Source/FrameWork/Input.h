#pragma once
#include "FrameWork\vector3.h"

class Input
{
private:
    static BYTE m_OldKeyState[256];
    static BYTE m_KeyState[256];

    static POINT m_MousePosition;      
    static POINT m_OldMousePosition;   
    static bool m_MouseButtons[3];     
    static bool m_OldMouseButtons[3];  
    static Vector3 m_MouseWorldPosition;

public:
    static void Init();
    static void Uninit();
    static void Update();

    static bool GetKeyPress(BYTE KeyCode);
    static bool GetKeyTrigger(BYTE KeyCode);

    static bool GetMouseRelease(int button);
    static bool GetMousePress(int button);      
    static bool GetMouseTrigger(int button);
   
    static POINT GetMousePosition() { return m_MousePosition; }
    static Vector3 GetMouseWorldPosition() { return m_MouseWorldPosition; }
    static Vector3 GetMouseDelta();            

    //获取鼠标相对于窗口中心的归一化坐标
    static Vector3 GetMouseNormalized() {
        float normalizedX = ((float)m_MousePosition.x / SCREEN_WIDTH - 0.5f) * 2.0f;  // -1到1
        float normalizedY = (0.5f - (float)m_MousePosition.y / SCREEN_HEIGHT) * 2.0f; // -1到1
        return Vector3(normalizedX, normalizedY, 0.0f);
    }

private:
    
    static Vector3 ScreenToWorldPosition(int screenX, int screenY);
    static void UpdateMouseWorldPosition();
};