// ========== ArcCollider.h ==========
#pragma once
#include "Collision\Collider.h"

// 前向声明
class SphereCollider;
class BoxCollider;

class ArcCollider : public Collider {
private:
    float m_Radius;
    float m_Angle;
    Vector3 m_Direction;
    std::function<void()> m_OnExpiredCallback;
public:
    ArcCollider(ColliderCategory category = ColliderCategory::DAMAGE);

    void SetRadius(float radius) { m_Radius = radius; }
    void SetAngle(float angle) { m_Angle = angle; }
    void SetDirection(Vector3 direction) { m_Direction = direction; }

    float GetRadius() const { return m_Radius; }
    float GetAngle() const { return m_Angle; }
    Vector3 GetDirection() const { return m_Direction; }

    bool CheckCollision(Collider* other, CollisionData& data) override;
    void GetBounds(Vector3& min, Vector3& max) override;
    void SetOnExpiredCallback(std::function<void()> callback) {
        m_OnExpiredCallback = callback;
    }
protected:
    void DrawDebugShape() override;

public:
    // 现在这些声明应该正确了
    bool CheckArcSphere(SphereCollider* other, CollisionData& data);
    bool CheckArcBox(BoxCollider* other, CollisionData& data);
    bool IsPointInArc(Vector3 point);
};