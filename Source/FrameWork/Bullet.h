#pragma once

#include "FrameWork\gameObject.h"
enum class BulletType
{
    Normal,
    Homing
};

class Bullet :public GameObject
{
private:
    class ModelRenderer* m_ModelRenderer;

    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    BulletType m_BulletType;
    Vector3 m_Velocity{};
    Vector3 m_StartPositon;
    Vector3 m_TargetPositon;
    Vector3 m_StartVector;
    Vector3 m_TargetVector;
    float m_Time;

    // 飞剑相关参数
    Vector3 m_Direction;           // 飞行方向
    float m_Speed;                 // 飞行速度
    bool m_IsSpinning;             // 是否旋转
    Vector3 m_SpinSpeed;           // 旋转速度
    float m_LifeTimer;             // 生存时间计时器
    float m_MaxLifeTime;           // 最大生存时间

public:
    void Init();
    void Draw();
    void Update();
    void Release();

    void SetVolocity(Vector3 velocity) { m_Velocity = velocity; }
    void SetBulletType(BulletType type) { m_BulletType = type; }

    void LaunchSword(Vector3 startPos, Vector3 direction, float speed = 12.0f);

    // 追踪方法
    void Shot(Vector3 StartPositon, Vector3 TargetPositon)
    {
        m_StartPositon = StartPositon;
        m_TargetPositon = TargetPositon;
        m_BulletType = BulletType::Homing;
        m_StartVector = Vector3(10.0f, 10.0f, 0.0f);
        m_TargetVector = Vector3(10.0f, -10.0f, 0.0f);
        m_Time = 0.0f;
    }

private:
    // 辅助方法
    void UpdateSwordRotation();
    void UpdateSwordMovement();
    Vector3 CalculateSwordRotation(const Vector3& direction);
};