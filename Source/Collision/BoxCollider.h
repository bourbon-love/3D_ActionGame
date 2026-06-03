// ========== BoxCollider.h ==========
#pragma once
#include "Collision\Collider.h"

// 前向声明，避免循环包含
class SphereCollider;

class BoxCollider : public Collider {
private:
    Vector3 m_Size;
    Vector3 m_Offset;

public:
    BoxCollider(ColliderCategory category = ColliderCategory::PHYSICS);

    void SetSize(Vector3 size) { m_Size = size; }
    void SetOffset(Vector3 offset) { m_Offset = offset; }

    Vector3 GetSize() const { return m_Size; }
    Vector3 GetOffset() const { return m_Offset; }
    Vector3 GetCenter() const { return m_Position + m_Offset; }

    bool CheckCollision(Collider* other, CollisionData& data) override;
    void GetBounds(Vector3& min, Vector3& max) override;

protected:
    void DrawDebugShape() override;

public:
    // 使用前向声明的类型
    bool CheckBoxBox(BoxCollider* other, CollisionData& data);
    bool CheckBoxSphere(SphereCollider* other, CollisionData& data);
};