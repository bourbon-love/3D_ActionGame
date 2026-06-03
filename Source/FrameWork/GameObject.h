#pragma once
#include "vector3.h"
#include "main.h"

class GameObject {
private:
protected:
    bool m_Destroy = false;
    Vector3 m_Position{ 0.0f, 0.0f, 0.0f };
    Vector3 m_Rotation{ 0.0f, 0.0f, 0.0f };
    Vector3 m_Scale{ 1.0f, 1.0f, 1.0f };

public:
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 必须添加虚析构函数!
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    virtual ~GameObject() = default;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 虚函数接口
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    virtual void Init() {}
    virtual void Draw() {}
    virtual void Update() {}
    virtual void Release() {}

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    //  2. 标记销毁
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    void SetDestroy() { m_Destroy = true; }
    bool GetDestroy() const { return m_Destroy; }

    // ❌ 删除这个危险的方法,由Scene统一管理
    // bool Destroy() { ... }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 返回const引用,提高效率
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    const Vector3& GetPosition() const { return m_Position; }
    void SetPosition(const Vector3& position) { m_Position = position; }

    const Vector3& GetRotation() const { return m_Rotation; }
    void SetRotation(const Vector3& rotation) { m_Rotation = rotation; }

    const Vector3& GetScale() const { return m_Scale; }
    void SetScale(const Vector3& scale) { m_Scale = scale; }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 方向向量获取
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Vector3 GetRight() const {
        XMMATRIX matrix = XMMatrixRotationRollPitchYaw(
            m_Rotation.x, m_Rotation.y, m_Rotation.z
        );
        Vector3 right;
        XMStoreFloat3((XMFLOAT3*)&right, matrix.r[0]);
        return right;
    }

    Vector3 GetForward() const {
        XMMATRIX matrix = XMMatrixRotationRollPitchYaw(
            m_Rotation.x, m_Rotation.y, m_Rotation.z
        );
        Vector3 forward;
        XMStoreFloat3((XMFLOAT3*)&forward, matrix.r[2]);
        return forward;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 距离计算
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float GetZDistance(const Vector3& position, const Vector3& forward) const {
        Vector3 direction = m_Position - position;
        return Vector3::dot(direction, forward);
    }

    float GetDistance(const Vector3& position) const {
        return (m_Position - position).length();
    }
};