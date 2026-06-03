
// ========== SphereCollider.h ==========
#pragma once
#include "Collision\Collider.h"

// 前向声明
class BoxCollider;

class SphereCollider : public Collider {
private:
    float m_Radius;
    Vector3 m_Offset;

public:
    SphereCollider(ColliderCategory category = ColliderCategory::PHYSICS);
    virtual ~SphereCollider() = default;

    void SetRadius(float radius) { m_Radius = radius; }
    void SetOffset(Vector3 offset) { m_Offset = offset; }

    float GetRadius() const { return m_Radius; }
    Vector3 GetOffset() const { return m_Offset; }
    Vector3 GetCenter() const { return m_Position + m_Offset; }

    bool CheckCollision(Collider* other, CollisionData& data) override;
    void GetBounds(Vector3& min, Vector3& max) override;

protected:
    void DrawDebugShape() override;

public:
    bool CheckSphereSphere(SphereCollider* other, CollisionData& data);
    bool CheckSphereBox(BoxCollider* other, CollisionData& data);
};