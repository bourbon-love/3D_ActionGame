// ========== ArcCollider.cpp ==========
#include "ArcCollider.h"
#include "Collision\SphereCollider.h"
#include "Collision\BoxCollider.h"
#include "ColliderLineRenderer.h"

ArcCollider::ArcCollider(ColliderCategory category)
    : Collider(ColliderType::ARC, category), m_Radius(1.0f), m_Angle(XM_PI * 0.5f), m_Direction(0, 0, 1) {
}

bool ArcCollider::CheckCollision(Collider* other, CollisionData& data) {
    if (!other || !m_IsActive || !other->IsActive()) return false;

    switch (other->GetType()) {
    case ColliderType::SPHERE:
        return CheckArcSphere(static_cast<SphereCollider*>(other), data);
    case ColliderType::BOX:
        return CheckArcBox(static_cast<BoxCollider*>(other), data);
    default:
        return false;
    }
}

bool ArcCollider::CheckArcSphere(SphereCollider* other, CollisionData& data) {
    Vector3 sphereCenter = other->GetCenter();
    float sphereRadius = other->GetRadius();

    printf("\n[CheckArcSphere] Checking...\n");
    printf("  Arc Center: (%.1f, %.1f, %.1f)\n",
        m_Position.x, m_Position.y, m_Position.z);
    printf("  Arc Radius: %.1f, Angle: %.1f°\n",
        m_Radius, m_Angle * (180.0f / XM_PI));
    printf("  Sphere Center: (%.1f, %.1f, %.1f)\n",
        sphereCenter.x, sphereCenter.y, sphereCenter.z);
    printf("  Sphere Radius: %.1f\n", sphereRadius);

    bool sphereCenterInArc = IsPointInArc(sphereCenter);
    printf("  Sphere center in arc: %s\n", sphereCenterInArc ? "YES" : "NO");


    // 首先检查球心是否在扇形范围内
    if (!IsPointInArc(sphereCenter)) {
        // 球心不在扇形内，检查球体是否与扇形边界相交
        Vector3 toSphere = sphereCenter - m_Position;
        toSphere.y = 0.0f; // 忽略Y轴
        float distanceToSphere = toSphere.length();

        // 如果距离太远，肯定不相交
        if (distanceToSphere > m_Radius + sphereRadius) {
            return false;
        }

        // 检查与弧边的距离
        if (distanceToSphere + sphereRadius >= m_Radius && distanceToSphere - sphereRadius <= m_Radius) {
            // 可能与弧边相交，需要更精确的检查
            // 简化处理：如果球体足够接近弧边，认为相交
            if (abs(distanceToSphere - m_Radius) <= sphereRadius) {
                data.other = other;
                data.hitPoint = m_Position + toSphere.normalize() * m_Radius;
                data.hitNormal = toSphere.normalize();
                data.penetration = sphereRadius - abs(distanceToSphere - m_Radius);
                data.category = other->GetCategory();
                return true;
            }
        }
        printf("  Edge check: NO COLLISION\n");
        return false;
    }
    else {
        // 球心在扇形内，检查距离
        Vector3 toSphere = sphereCenter - m_Position;
        toSphere.y = 0.0f;
        float distanceToSphere = toSphere.length();

        printf("  Distance to sphere: %.2f\n", distanceToSphere);

        if (distanceToSphere <= m_Radius + sphereRadius) {
            printf("  COLLISION DETECTED!\n");
            data.other = other;
            data.hitPoint = sphereCenter;
            data.hitNormal = distanceToSphere > 0.001f ? toSphere.normalize() : Vector3(0, 1, 0);
            data.penetration = (m_Radius + sphereRadius) - distanceToSphere;
            data.category = other->GetCategory();
            return true;
        }
    }
    printf("  NO COLLISION\n");
    return false;
}

bool ArcCollider::CheckArcBox(BoxCollider* other, CollisionData& data) {
    // 简化的盒子-扇形检测
    // 检查盒子的中心和顶点是否在扇形内
    Vector3 boxCenter = other->GetCenter();

    if (IsPointInArc(boxCenter)) {
        Vector3 toBox = boxCenter - m_Position;
        toBox.y = 0.0f;
        float distanceToBox = toBox.length();

        if (distanceToBox <= m_Radius) {
            data.other = other;
            data.hitPoint = boxCenter;
            data.hitNormal = distanceToBox > 0.001f ? toBox.normalize() : Vector3(0, 1, 0);
            data.penetration = m_Radius - distanceToBox;
            data.category = other->GetCategory();
            return true;
        }
    }

    return false;
}

bool ArcCollider::IsPointInArc(Vector3 point) {
    Vector3 toPoint = point - m_Position;
    toPoint.y = 0.0f; // 忽略Y轴

    float distanceToPoint = toPoint.length();

    // 首先检查距离
    if (distanceToPoint > m_Radius) {
        printf("[IsPointInArc] Point too far: %.2f > %.2f (Radius)\n",
            distanceToPoint, m_Radius);
        return false;
    }

    if (distanceToPoint < 0.1f) {
        printf("[IsPointInArc] Point too close: %.2f < 0.1\n", distanceToPoint);
        return false;
    }

    // 检查角度
    toPoint.normalizeInPlace();

    float toPointLength = sqrtf(toPoint.x * toPoint.x + toPoint.z * toPoint.z);
    if (fabs(toPointLength - 1.0f) > 0.01f) {
        printf("[IsPointInArc] ERROR: ToPoint not normalized! Length=%.3f\n", toPointLength);
    }

    // 计算目标方向与扇形中心方向的夹角
    float dotProduct = toPoint.x * m_Direction.x + toPoint.z * m_Direction.z;
    dotProduct = fmaxf(-1.0f, fminf(1.0f, dotProduct)); // 限制范围

    float angleToPoint = acosf(dotProduct);
    float halfAngle = m_Angle * 0.5f;


    bool inAngle = angleToPoint <= halfAngle;

    printf("  Angle: %.1f° (Half: %.1f°) -> %s\n",
        angleToPoint * (180.0f / XM_PI),
        halfAngle * (180.0f / XM_PI),
        inAngle ? "INSIDE" : "OUTSIDE");

    return inAngle;
}

void ArcCollider::GetBounds(Vector3& min, Vector3& max) {
    Vector3 radius = Vector3(m_Radius, 0.5f, m_Radius); // Y轴给个小的高度
    min = m_Position - radius;
    max = m_Position + radius;
}

void ArcCollider::DrawDebugShape() {
    if (!s_LineRenderer) return;

    XMFLOAT4 color = m_IsTrigger ? XMFLOAT4(0, 1, 1, 1) : XMFLOAT4(0, 0, 1, 1); // 青色=触发器，蓝色=物理
    s_LineRenderer->AddArc(m_Position, m_Direction, m_Radius, m_Angle, color);
}
