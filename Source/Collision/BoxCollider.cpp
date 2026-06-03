// ========== BoxCollider.cpp ==========
#include "Collision\BoxCollider.h"
#include "Collision\SphereCollider.h"
#include "ColliderLineRenderer.h"

BoxCollider::BoxCollider(ColliderCategory category)
    : Collider(ColliderType::BOX, category), m_Size(1.0f, 1.0f, 1.0f), m_Offset(0.0f, 0.0f, 0.0f) {
}

bool BoxCollider::CheckCollision(Collider* other, CollisionData& data) {
    if (!other || !m_IsActive || !other->IsActive()) return false;

    switch (other->GetType()) {
    case ColliderType::BOX:
        return CheckBoxBox(static_cast<BoxCollider*>(other), data);
    case ColliderType::SPHERE:
        return CheckBoxSphere(static_cast<SphereCollider*>(other), data);
    default:
        return false;
    }
}

bool BoxCollider::CheckBoxBox(BoxCollider* other, CollisionData& data) {
    Vector3 center1 = GetCenter();
    Vector3 center2 = other->GetCenter();
    Vector3 halfSize1 = m_Size * 0.5f;
    Vector3 halfSize2 = other->GetSize() * 0.5f;

    Vector3 distance = center2 - center1;
    Vector3 overlap = (halfSize1 + halfSize2) - Vector3(abs(distance.x), abs(distance.y), abs(distance.z));

    if (overlap.x > 0 && overlap.y > 0 && overlap.z > 0) {
        // 发生碰撞，填充碰撞数据
        data.other = other;
        data.hitPoint = center1 + distance * 0.5f;

        // 找到最小重叠轴作为分离方向
        if (overlap.x <= overlap.y && overlap.x <= overlap.z) {
            data.hitNormal = Vector3(distance.x > 0 ? 1.0f : -1.0f, 0, 0);
            data.penetration = overlap.x;
        }
        else if (overlap.y <= overlap.z) {
            data.hitNormal = Vector3(0, distance.y > 0 ? 1.0f : -1.0f, 0);
            data.penetration = overlap.y;
        }
        else {
            data.hitNormal = Vector3(0, 0, distance.z > 0 ? 1.0f : -1.0f);
            data.penetration = overlap.z;
        }

        data.category = other->GetCategory();
        return true;
    }

    return false;
}

bool BoxCollider::CheckBoxSphere(SphereCollider* other, CollisionData& data) {
    Vector3 boxCenter = GetCenter();
    Vector3 sphereCenter = other->GetCenter();
    Vector3 halfSize = m_Size * 0.5f;
    float radius = other->GetRadius();

    Vector3 closest = sphereCenter;
    Vector3 boxMin = boxCenter - halfSize;
    Vector3 boxMax = boxCenter + halfSize;

    closest = closest.clamp(boxMin, boxMax);

    Vector3 distance = sphereCenter - closest;
    float distanceLength = distance.length();

    if (distanceLength <= radius) {
        data.other = other;
        data.hitPoint = closest;
        data.hitNormal = distanceLength > 0.001f ? distance.normalize() : Vector3(0, 1, 0);
        data.penetration = radius - distanceLength;
        data.category = other->GetCategory();
        return true;
    }

    return false;
}
void BoxCollider::GetBounds(Vector3& min, Vector3& max) {
    Vector3 center = GetCenter();
    Vector3 halfSize = m_Size * 0.5f;
    min = center - halfSize;
    max = center + halfSize;
}

void BoxCollider::DrawDebugShape() {
    if (!s_LineRenderer) return;

    XMFLOAT4 color = m_IsTrigger ? XMFLOAT4(0, 1, 1, 1) : XMFLOAT4(1, 0, 0, 1); // 青色=触发器，红色=物理
    s_LineRenderer->AddBox(GetCenter(), m_Size, color);
}