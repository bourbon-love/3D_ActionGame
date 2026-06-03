#include "FrameWork\main.h"
#include "FrameWork\input.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\camera.h"
#include "FrameWork\player.h"

BYTE Input::m_OldKeyState[256];
BYTE Input::m_KeyState[256];

POINT Input::m_MousePosition = { 0, 0 };
POINT Input::m_OldMousePosition = { 0, 0 };
bool Input::m_MouseButtons[3] = { false, false, false };
bool Input::m_OldMouseButtons[3] = { false, false, false };
Vector3 Input::m_MouseWorldPosition = Vector3(0.0f, 0.0f, 0.0f);

void Input::Init()
{
    memset(m_OldKeyState, 0, 256);
    memset(m_KeyState, 0, 256);

    // 初始化
    memset(m_MouseButtons, false, sizeof(m_MouseButtons));
    memset(m_OldMouseButtons, false, sizeof(m_OldMouseButtons));

    GetCursorPos(&m_MousePosition);
    ScreenToClient(GetWindow(), &m_MousePosition);
    m_OldMousePosition = m_MousePosition;
}

void Input::Uninit()
{
}

void Input::Update()
{
    memcpy(m_OldKeyState, m_KeyState, 256);
    GetKeyboardState(m_KeyState);


    memcpy(m_OldMouseButtons, m_MouseButtons, sizeof(m_MouseButtons));

    m_MouseButtons[0] = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;  // 左
    m_MouseButtons[1] = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;  // 右
    m_MouseButtons[2] = (GetAsyncKeyState(VK_MBUTTON) & 0x8000) != 0;  // 中

    m_OldMousePosition = m_MousePosition;
    GetCursorPos(&m_MousePosition);

    ScreenToClient(GetWindow(), &m_MousePosition);

    UpdateMouseWorldPosition();
}

bool Input::GetKeyPress(BYTE KeyCode)
{
    return (m_KeyState[KeyCode] & 0x80) != 0;
}

bool Input::GetKeyTrigger(BYTE KeyCode)
{
    return ((m_KeyState[KeyCode] & 0x80) && !(m_OldKeyState[KeyCode] & 0x80));
}

bool Input::GetMouseRelease(int button)
{
    if (button < 0 || button >= 3) return false;

    return m_OldMouseButtons[button] && !m_MouseButtons[button];
}

bool Input::GetMousePress(int button)
{
    if (button < 0 || button >= 3) return false;
    return m_MouseButtons[button];
}

bool Input::GetMouseTrigger(int button)
{
    if (button < 0 || button >= 3) return false;
    return m_MouseButtons[button] && !m_OldMouseButtons[button];
}

Vector3 Input::GetMouseDelta()
{
    return Vector3(
        (float)(m_MousePosition.x - m_OldMousePosition.x),
        (float)(m_MousePosition.y - m_OldMousePosition.y),
        0.0f
    );
}

Vector3 Input::ScreenToWorldPosition(int screenX, int screenY)
{
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();

    if (!camera || !player) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }

    Vector3 playerPos = player->GetPosition();

    float screenCenterX = SCREEN_WIDTH * 0.5f;
    float screenCenterY = SCREEN_HEIGHT * 0.5f;

    float normalizedX = (screenX - screenCenterX) / screenCenterX;
    float normalizedY = (screenCenterY - screenY) / screenCenterY;

    float worldRangeX = 15.0f; 
    float worldRangeZ = 10.0f;  

    Vector3 worldPos;
    worldPos.x = playerPos.x + normalizedX * worldRangeX;
    worldPos.y = 0.0f;
    worldPos.z = playerPos.z + normalizedY * worldRangeZ;

    Vector3 toMouse = worldPos - playerPos;
    float distance = toMouse.length();
    if (distance > 20.0f) {  // 最大20单位距离
        toMouse.normalize();
        worldPos = playerPos + toMouse * 20.0f;
    }

    return worldPos;
}

void Input::UpdateMouseWorldPosition()
{
    m_MouseWorldPosition = ScreenToWorldPosition(m_MousePosition.x, m_MousePosition.y);
}