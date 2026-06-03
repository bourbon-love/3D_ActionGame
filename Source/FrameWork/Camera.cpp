#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\camera.h"
#include "FrameWork\vector3.h"
#include "FrameWork\player.h"
#include "FrameWork\manager.h"
#include "FrameWork\input.h"
#include "Scene\scene.h"

void Camera::Init()
{
    m_Position = { 0.0f, 1.0f, -5.0f };

    m_FreeCameraMode = false;
    m_CameraSpeed = 0.3f;
    m_MouseSensitivity = 0.003f;
    m_ZoomSpeed = 2.0f;
    m_CurrentZoom = 15.0f;
    m_FreeCameraPosition = m_Position;
    m_FreeCameraRotation = m_Rotation;
    m_FirstMouseMove = true;

    m_CinematicProgress = 0.0f;
    m_CinematicDuration = 2.0f;
    m_CinematicReturning = false;
    m_ShakeOffset = Vector3::Zero();
    m_BasePosition = m_Position;
    m_IsOrthographic = false;  
    m_CameraMode = CameraMode::FOLLOW_PLAYER;  
}

void Camera::Release()
{
}

void Camera::Update()
{

    if (Input::GetKeyTrigger('P')) {
        m_FreeCameraMode = !m_FreeCameraMode;
        m_FirstMouseMove = true;

        if (m_FreeCameraMode) {
            m_CameraMode = CameraMode::FREE_CAMERA;
            m_FreeCameraPosition = m_Position;
            m_FreeCameraRotation = m_Rotation;
        }
        else {
            m_CameraMode = CameraMode::FOLLOW_PLAYER;
        }
    }

    switch (m_CameraMode) {
    case CameraMode::FOLLOW_PLAYER:
        UpdateFollowCamera();
        break;

    case CameraMode::FREE_CAMERA:
        UpdateFreeCamera();
        break;

    case CameraMode::CINEMATIC_FOCUS:
        UpdateCinematicCamera();
        break;

    case CameraMode::ORTHOGRAPHIC_2D:  
        UpdateOrthographic2D();
        break;
    }
    m_BasePosition = m_Position;

}

void Camera::Draw()
{
    Vector3 finalPosition = m_BasePosition + m_ShakeOffset;

    if (m_IsOrthographic) {
        float width = 20.0f;  
        float height = 15.0f; 
        m_Projection = XMMatrixOrthographicLH(
            width,
            height,
            0.1f,    // 近裁剪面
            50.0f  // 远裁剪面
        );
        static bool printed = false;
        if (!printed) {
            printf(" Ortho range: near=0.1, far=50.0\n");
            printf("   Visible Z range: %.2f to %.2f\n",
                finalPosition.z + 0.1f,
                finalPosition.z + 50.0f);
            printed = true;
        }
    }
    else {
        m_Projection = XMMatrixPerspectiveFovLH(
            1.0f,
            (float)SCREEN_WIDTH / SCREEN_HEIGHT,
            1.0f,
            10000.0f
        );
    }

    Renderer::SetProjectionMatrix(m_Projection);

    XMFLOAT3 up = XMFLOAT3(0.0f, 1.0f, 0.0f);
    m_view = XMMatrixLookAtLH(
        XMLoadFloat3((XMFLOAT3*)&finalPosition),
        XMLoadFloat3((XMFLOAT3*)&m_Target),
        XMLoadFloat3(&up)
    );

    Renderer::SetViewMatrix(m_view);
}

Vector3 Camera::GetHorizontalForward()
{
    Vector3 forward = GetForward();
    forward.y = 0.0f;
    forward.normalize();
    return forward;
}

Vector3 Camera::GetHorizontalRight()
{
    Vector3 right = GetRight();
    right.y = 0.0f;
    if (right.length() > 0.01f) {
        right.normalize();
    }
    return right;
}

void Camera::ApplyShakeOffset(const Vector3& offset)
{
    m_ShakeOffset = offset;
}

void Camera::ResetShakeOffset()
{
    m_ShakeOffset = Vector3::Zero();
}

void Camera::FocusOnTarget(Vector3 targetPos, Vector3 cameraPos, float duration)
{
    if (m_CameraMode == CameraMode::FREE_CAMERA) {
        printf(" freeCamera will no focus\n");
        return;
    }

    m_CinematicStartPosition = cameraPos;
    m_CinematicStartTarget = m_Target;
    m_CinematicTarget = targetPos;
    m_CinematicDuration = duration;
    m_CinematicProgress = 0.0f;
    m_CinematicReturning = false;

    m_CameraMode = CameraMode::CINEMATIC_FOCUS;
}

void Camera::EndCinematic()
{
    if (m_CameraMode == CameraMode::CINEMATIC_FOCUS) {
        m_CameraMode = CameraMode::FOLLOW_PLAYER;
        m_CinematicReturning = false;
    }
}

void Camera::UpdateOrthographic2D()
{
    // Title场景的固定相机
    // 相机在屏幕前方20单位，向后看屏幕中心
    m_Position = Vector3(0.0f, 0.0f, -20.0f);
    m_Target = Vector3(0.0f, 0.0f, 0.0f);

    // 2D场景不需要动态更新位置，保持固定即可
}

void Camera::UpdateFreeCamera()
{
    float deltaTime = Manager::GetDeltaTime();

    if (Input::GetKeyTrigger('B')) {
        printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
        printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
        printf("position: (%.2f, %.2f, %.2f)\n",
            m_Position.x, m_Position.y, m_Position.z);
    }

    POINT currentMousePos;
    GetCursorPos(&currentMousePos);

    if (!m_FirstMouseMove) {
        float deltaX = (float)(currentMousePos.x - m_LastMousePos.x) * m_MouseSensitivity;
        float deltaY = (float)(currentMousePos.y - m_LastMousePos.y) * m_MouseSensitivity;

        m_FreeCameraRotation.y += deltaX;
        m_FreeCameraRotation.x += deltaY;

        if (m_FreeCameraRotation.x > XM_PI * 0.49f) m_FreeCameraRotation.x = XM_PI * 0.49f;
        if (m_FreeCameraRotation.x < -XM_PI * 0.49f) m_FreeCameraRotation.x = -XM_PI * 0.49f;
    }
    else {
        m_FirstMouseMove = false;
    }

    m_LastMousePos = currentMousePos;

    Vector3 forward, right, up;
    forward.x = sinf(m_FreeCameraRotation.y) * cosf(m_FreeCameraRotation.x);
    forward.y = -sinf(m_FreeCameraRotation.x);
    forward.z = cosf(m_FreeCameraRotation.y) * cosf(m_FreeCameraRotation.x);
    forward.normalize();

    right.x = cosf(m_FreeCameraRotation.y);
    right.y = 0.0f;
    right.z = -sinf(m_FreeCameraRotation.y);
    right.normalize();

    up = Vector3(0.0f, 1.0f, 0.0f);

    Vector3 movement(0.0f, 0.0f, 0.0f);
    if (Input::GetKeyPress('W')) movement += forward;
    if (Input::GetKeyPress('S')) movement -= forward;
    if (Input::GetKeyPress('A')) movement -= right;
    if (Input::GetKeyPress('D')) movement += right;

    float currentSpeed = m_CameraSpeed;
    if (Input::GetKeyPress(VK_SHIFT)) {
        currentSpeed *= 3.0f;
    }

    m_FreeCameraPosition += movement * currentSpeed;

    if (Input::GetKeyPress(VK_UP)) {
        m_CameraSpeed += m_ZoomSpeed * deltaTime;
        if (m_CameraSpeed > 2.0f) m_CameraSpeed = 2.0f;
    }
    if (Input::GetKeyPress(VK_DOWN)) {
        m_CameraSpeed -= m_ZoomSpeed * deltaTime;
        if (m_CameraSpeed < 0.1f) m_CameraSpeed = 0.1f;
    }

    m_Position = m_FreeCameraPosition;
    m_Target = m_Position + forward;
    m_Rotation = m_FreeCameraRotation;
}

void Camera::UpdateFollowCamera()
{
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();

    if (!player) {
        return;
    }

    m_Target = player->GetPosition() + Vector3(0.0f, 1.0f, 0.0f);
    m_Target += GetRight() * 0.5;
    m_Position = m_Target
        + Vector3(-sinf(m_Rotation.y), 1.3f, -cosf(m_Rotation.y)) * 15.0f;
}

void Camera::UpdateCinematicCamera()
{
    float deltaTime = Manager::GetDeltaTime();
    m_CinematicProgress += deltaTime / m_CinematicDuration;

    if (Input::GetKeyTrigger(VK_SPACE)) {
        EndCinematic();
        return;
    }

    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) {
        EndCinematic();
        return;
    }

    Vector3 playerPos = player->GetPosition();

    if (!m_CinematicReturning) {
        m_Position = playerPos;
        m_Position.y += 20.0f;

        m_Target = m_CinematicTarget;
        m_Target.y -= 5.0f;

        if (m_CinematicProgress >= 1.0f) {
            m_CinematicReturning = true;
            m_CinematicProgress = 0.0f;
            m_CinematicDuration = 0.5f;
            m_CinematicStartPosition = m_Position;
            m_CinematicStartTarget = m_Target;
        }
    }
    else {
        Vector3 targetPlayerFocus = playerPos + Vector3(0.0f, 1.0f, 0.0f);
        Vector3 targetCameraPos = targetPlayerFocus
            + Vector3(-sinf(m_Rotation.y), 1.3f, -cosf(m_Rotation.y)) * 15.0f;

        float t = m_CinematicProgress;
        m_Position = lerp(m_CinematicStartPosition, targetCameraPos, t);
        m_Target = lerp(m_CinematicStartTarget, targetPlayerFocus, t);

        if (m_CinematicProgress >= 1.0f) {
            m_CameraMode = CameraMode::FOLLOW_PLAYER;
            m_CinematicReturning = false;
        }
    }
}

bool Camera::CheckView(Vector3 Position, float Size)
{
    XMMATRIX vp;
    vp = m_view * m_Projection;

    XMMATRIX invVp;
    invVp = XMMatrixInverse(nullptr, vp);

    XMFLOAT3 vpos[4];
    vpos[0] = XMFLOAT3(-1.0f, 1.0f, 1.0f);
    vpos[1] = XMFLOAT3(1.0f, 1.0f, 1.0f);
    vpos[2] = XMFLOAT3(-1.0f, -1.0f, 1.0f);
    vpos[3] = XMFLOAT3(-1.0f, -1.0f, 1.0f);

    XMVECTOR vposv[4];
    vposv[0] = XMLoadFloat3(&vpos[0]);
    vposv[1] = XMLoadFloat3(&vpos[1]);
    vposv[2] = XMLoadFloat3(&vpos[2]);
    vposv[3] = XMLoadFloat3(&vpos[3]);

    XMVECTOR wposv[4];
    wposv[0] = XMVector3TransformCoord(vposv[0], invVp);
    wposv[1] = XMVector3TransformCoord(vposv[1], invVp);
    wposv[2] = XMVector3TransformCoord(vposv[2], invVp);
    wposv[3] = XMVector3TransformCoord(vposv[3], invVp);

    XMFLOAT3 wpos[4];
    XMStoreFloat3(&wpos[0], wposv[0]);
    XMStoreFloat3(&wpos[1], wposv[1]);
    XMStoreFloat3(&wpos[2], wposv[2]);
    XMStoreFloat3(&wpos[3], wposv[3]);

    Vector3 v;
    v = Position - m_Position;

    Vector3 wp[4];
    wp[0] = Vector3(wpos[0].x, wpos[0].y, wpos[0].z);
    wp[1] = Vector3(wpos[1].x, wpos[1].y, wpos[1].z);
    wp[2] = Vector3(wpos[2].x, wpos[2].y, wpos[2].z);
    wp[3] = Vector3(wpos[3].x, wpos[3].y, wpos[3].z);

    {
        Vector3 v1, v2;
        v1 = wp[0] - m_Position;
        v2 = wp[2] - m_Position;

        Vector3 n;
        n = cross(v1, v2);
        n.normalize();
        float d;
        d = dot(n, v);

        if (d < -Size)
            return false;
    }

    {
        Vector3 v1, v2;
        v1 = wp[1] - m_Position;
        v2 = wp[3] - m_Position;

        Vector3 n;
        n = cross(v1, v2);

        float d;
        d = dot(n, v);

        if (d < 0.0f) return false;
    }

    {
        Vector3 v1, v2;
        v1 = wp[0] - m_Position;
        v2 = wp[1] - m_Position;

        Vector3 n;
        n = cross(v1, v2);

        float d;
        d = dot(n, v);

        if (d < 0.0f) return false;
    }

    {
        Vector3 v1, v2;
        v1 = wp[2] - m_Position;
        v2 = wp[3] - m_Position;

        Vector3 n;
        n = cross(v1, v2);

        float d;
        d = dot(n, v);

        if (d < 0.0f) return false;
    }

    return true;
}