#pragma once
#include "FrameWork\gameObject.h"

enum class CameraMode {
    FOLLOW_PLAYER,
    FREE_CAMERA,
    CINEMATIC_FOCUS,
    ORTHOGRAPHIC_2D 
};

class Camera : public GameObject
{
private:
    XMMATRIX m_Projection;
    XMMATRIX m_view;
    Vector3 m_Target{ 0.0f, 0.0f, 0.0f };
    CameraMode m_CameraMode;

    // movecamera
    bool m_FreeCameraMode;
    float m_CameraSpeed;
    float m_MouseSensitivity;
    float m_ZoomSpeed;
    float m_CurrentZoom;
    Vector3 m_FreeCameraPosition;
    Vector3 m_FreeCameraRotation;
    POINT m_LastMousePos;
    bool m_FirstMouseMove;

    Vector3 m_CinematicTarget;
    Vector3 m_CinematicStartPosition;
    Vector3 m_CinematicStartTarget;
    Vector3 m_ShakeOffset;
    Vector3 m_BasePosition;
    float m_CinematicProgress;
    float m_CinematicDuration;
    bool m_CinematicReturning;

    bool m_IsOrthographic;  

public:
    void Init();
    void Draw();
    void Update();
    void Release();

    XMMATRIX GetViewMatrix() { return m_view; }

    void SetTarget(Vector3 target) { m_Target = target; }
    Vector3 GetTarget() { return m_Target; }

    void LookAt(Vector3 target) {
        m_Target = target;
        Vector3 direction = target - m_Position;
        direction.normalize();
        m_Rotation.y = atan2f(direction.x, direction.z);
        m_Rotation.x = asinf(-direction.y);
        m_FreeCameraRotation = m_Rotation;
    }

    Vector3 GetHorizontalForward();
    Vector3 GetHorizontalRight();

    void ApplyShakeOffset(const Vector3& offset);
    void ResetShakeOffset();
    Vector3 GetShakeOffset() const { return m_ShakeOffset; }

    void FocusOnTarget(Vector3 targetPos, Vector3 cameraPos, float duration = 2.0f);
    bool IsInCinematicMode() const { return m_CameraMode == CameraMode::CINEMATIC_FOCUS; }
    void EndCinematic();

    bool CheckView(Vector3 Position, float Size);

    // 设置为2D正交模式
    void SetOrthographic2D() {
        m_CameraMode = CameraMode::ORTHOGRAPHIC_2D;
        m_IsOrthographic = true;
    }

    //  恢复3D透视模式
    void SetPerspective3D() {
        m_CameraMode = CameraMode::FOLLOW_PLAYER;
        m_IsOrthographic = false;
    }

   /* Vector3 GetForward() {
        Vector3 forward = m_Target - m_Position;
        forward.normalize();
        return forward;
    }

    Vector3 GetRight() {
        Vector3 forward = GetForward();
        Vector3 up(0.0f, 1.0f, 0.0f);
        Vector3 right = cross(up, forward);
        right.normalize();
        return right;
    }*/
private:
    void UpdateFreeCamera();
    void UpdateFollowCamera();
    void UpdateCinematicCamera();
    void UpdateOrthographic2D();  
};