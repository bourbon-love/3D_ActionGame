// ========== ColliderManager.h - 碰撞管理器 ==========
#pragma once
#include "FrameWork\main.h"
#include "FrameWork\gameObject.h"
#include "Collision\Collider.h"
#include <vector>
#include <unordered_set>
#include <set>

class ColliderManager : public GameObject {
private:
    std::vector<Collider*> m_Colliders;

    std::set<std::pair<Collider*, Collider*>> m_ActiveCollisions;
public:
    void Init() override;
    void Update() override;
    void Draw() override {}
    void Release() override;

    // 碰撞体管理
    void RegisterCollider(Collider* collider);
    void UnregisterCollider(Collider* collider);

    // 查询功能
    std::vector<Collider*> GetCollidersInRange(Vector3 center, float radius);
    std::vector<Collider*> GetCollidersByCategory(ColliderCategory category);
    Collider* GetNearestCollider(Vector3 position, ColliderCategory category);
    void ClearAllColliders();

private:
    void CheckCollisions();
    bool IsCollisionActive(Collider* a, Collider* b);
    void AddActiveCollision(Collider* a, Collider* b);
    void RemoveActiveCollision(Collider* a, Collider* b);
};
