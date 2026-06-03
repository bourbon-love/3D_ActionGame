// ========== SphereCollider.cpp ==========
#include "Collision\SphereCollider.h"
#include "Collision\BoxCollider.h"
#include "ColliderLineRenderer.h"

SphereCollider::SphereCollider(ColliderCategory category)
    : Collider(ColliderType::SPHERE, category), m_Radius(1.0f), m_Offset(0.0f, 0.0f, 0.0f) {
}

bool SphereCollider::CheckCollision(Collider* other, CollisionData& data) {
    if (!other || !m_IsActive || !other->IsActive()) return false;

    switch (other->GetType()) {
    case ColliderType::SPHERE:
        return CheckSphereSphere(static_cast<SphereCollider*>(other), data);
    case ColliderType::BOX:
        return CheckSphereBox(static_cast<BoxCollider*>(other), data);
    default:
        return false;
    }
}

bool SphereCollider::CheckSphereSphere(SphereCollider* other, CollisionData& data) {
    Vector3 center1 = GetCenter();
    Vector3 center2 = other->GetCenter();
    float radius1 = m_Radius;
    float radius2 = other->GetRadius();

    Vector3 distance = center2 - center1;
    float distanceLength = distance.length();
    float combinedRadius = radius1 + radius2;

    if (distanceLength <= combinedRadius) {
        data.other = other;
        data.hitPoint = center1 + distance * (radius1 / combinedRadius);
        data.hitNormal = distanceLength > 0.001f ? distance.normalize() : Vector3(0, 1, 0);
        data.penetration = combinedRadius - distanceLength;
        data.category = other->GetCategory();
        return true;
    }

    return false;
}

bool SphereCollider::CheckSphereBox(BoxCollider* other, CollisionData& data) {
    // 调用盒子的检测方法，然后反转法线
    CollisionData tempData;
    if (other->CheckBoxSphere(this, tempData)) {
        data = tempData;
        data.other = other;
        data.hitNormal = data.hitNormal * -1.0f; // 反转法线
        data.category = other->GetCategory();
        return true;
    }
    return false;
}

void SphereCollider::GetBounds(Vector3& min, Vector3& max) {
    Vector3 center = GetCenter();
    Vector3 radius = Vector3(m_Radius, m_Radius, m_Radius);
    min = center - radius;
    max = center + radius;
}

void SphereCollider::DrawDebugShape() {
    if (!s_LineRenderer) return;

    XMFLOAT4 color = m_IsTrigger ? XMFLOAT4(0, 1, 1, 1) : XMFLOAT4(0, 1, 0, 1); // 青色=触发器，绿色=物理
    s_LineRenderer->AddSphere(GetCenter(), m_Radius, color);
}