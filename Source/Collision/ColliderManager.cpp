#include "Collision\ColliderManager.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"

void ColliderManager::Init() {

}

void ColliderManager::Update() {
    CheckCollisions();
}

void ColliderManager::Release() {
    m_Colliders.clear();
    m_ActiveCollisions.clear();
}

void ColliderManager::RegisterCollider(Collider* collider) {
    if (collider && std::find(m_Colliders.begin(), m_Colliders.end(), collider) == m_Colliders.end()) {
        m_Colliders.push_back(collider);
    }
}

void ColliderManager::UnregisterCollider(Collider* collider) {
    if (!collider) return;

    auto it = std::find(m_Colliders.begin(), m_Colliders.end(), collider);
    if (it != m_Colliders.end()) {
        m_Colliders.erase(it);
    }

    for (auto it = m_ActiveCollisions.begin(); it != m_ActiveCollisions.end();) {
        if (it->first == collider || it->second == collider) {
            it = m_ActiveCollisions.erase(it);
        }
        else {
            ++it;
        }
    }
}

bool ColliderManager::IsCollisionActive(Collider* a, Collider* b) {
    auto pair1 = std::make_pair(a, b);
    auto pair2 = std::make_pair(b, a);
    return m_ActiveCollisions.find(pair1) != m_ActiveCollisions.end() ||
        m_ActiveCollisions.find(pair2) != m_ActiveCollisions.end();
}

void ColliderManager::AddActiveCollision(Collider* a, Collider* b) {
    m_ActiveCollisions.insert(std::make_pair(a, b));
}

void ColliderManager::RemoveActiveCollision(Collider* a, Collider* b) {
    auto pair1 = std::make_pair(a, b);
    auto pair2 = std::make_pair(b, a);
    m_ActiveCollisions.erase(pair1);
    m_ActiveCollisions.erase(pair2);
}
void ColliderManager::ClearAllColliders() {
    for (auto collider : m_Colliders) {
        if (collider) {
            collider->SetParentObject(nullptr);
        }
    }

    m_Colliders.clear();
    m_ActiveCollisions.clear();

}


void ColliderManager::CheckCollisions() {
    static int checkCount = 0;
    checkCount++;

    // 每秒输出一次基本信息
    if (checkCount % 60 == 0) {

        int damageCount = 0, physicsCount = 0;
        for (auto collider : m_Colliders) {
            if (collider->GetCategory() == ColliderCategory::DAMAGE) damageCount++;
            if (collider->GetCategory() == ColliderCategory::PHYSICS) physicsCount++;
        }
    }

    for (size_t i = 0; i < m_Colliders.size(); ++i) {
        for (size_t j = i + 1; j < m_Colliders.size(); ++j) {
            Collider* a = m_Colliders[i];
            Collider* b = m_Colliders[j];

            if (!a->IsActive() || !b->IsActive()) continue;
            if (a->ShouldIgnore(b) || b->ShouldIgnore(a)) continue;

            bool aCollidesWithB = a->ShouldCollideWith(b->GetCategory());
            bool bCollidesWithA = b->ShouldCollideWith(a->GetCategory());



            CollisionData dataA, dataB;
            bool colliding = a->CheckCollision(b, dataA);

            if ((a->GetCategory() == ColliderCategory::DAMAGE && b->GetCategory() == ColliderCategory::PHYSICS) ||
                (a->GetCategory() == ColliderCategory::PHYSICS && b->GetCategory() == ColliderCategory::DAMAGE)) {


                bool wasColliding = IsCollisionActive(a, b);

                if (colliding && !wasColliding) {

                    // 开始碰撞
                    AddActiveCollision(a, b);

                    if (a->IsTrigger() || b->IsTrigger()) {
                        // 触发器事件
                        if (a->m_OnTriggerEnter) {
                            a->m_OnTriggerEnter(dataA);
                        }
                        if (b->m_OnTriggerEnter) {
                            dataB = dataA;
                            dataB.other = a;
                            dataB.hitNormal = dataB.hitNormal * -1.0f;
                            dataB.category = a->GetCategory();
                            b->m_OnTriggerEnter(dataB);
                        }
                    }
                    else {
                        // 物理碰撞事件
                        if (a->m_OnCollisionEnter) a->m_OnCollisionEnter(dataA);
                        if (b->m_OnCollisionEnter) {
                            dataB = dataA;
                            dataB.other = a;
                            dataB.hitNormal = dataB.hitNormal * -1.0f;
                            dataB.category = a->GetCategory();
                            b->m_OnCollisionEnter(dataB);
                        }
                    }
                }
                else if (!colliding && wasColliding) {
                    // 结束碰撞
                    RemoveActiveCollision(a, b);

                    if (a->IsTrigger() || b->IsTrigger()) {
                        if (a->m_OnTriggerExit) a->m_OnTriggerExit(dataA);
                        if (b->m_OnTriggerExit) b->m_OnTriggerExit(dataB);
                    }
                    else {
                        if (a->m_OnCollisionExit) a->m_OnCollisionExit(dataA);
                        if (b->m_OnCollisionExit) b->m_OnCollisionExit(dataB);
                    }
                }
            }
        }
    }
}
std::vector<Collider*> ColliderManager::GetCollidersInRange(Vector3 center, float radius) {
    std::vector<Collider*> result;
    for (auto collider : m_Colliders) {
        if (!collider->IsActive()) continue;

        Vector3 min, max;
        collider->GetBounds(min, max);
        Vector3 colliderCenter = (min + max) * 0.5f;

        if ((colliderCenter - center).length() <= radius) {
            result.push_back(collider);
        }
    }
    return result;
}

std::vector<Collider*> ColliderManager::GetCollidersByCategory(ColliderCategory category) {
    std::vector<Collider*> result;
    for (auto collider : m_Colliders) {
        if (collider->IsActive() && collider->GetCategory() == category) {
            result.push_back(collider);
        }
    }
    return result;
}

Collider* ColliderManager::GetNearestCollider(Vector3 position, ColliderCategory category) {
    Collider* nearest = nullptr;
    float minDistance = FLT_MAX;

    for (auto collider : m_Colliders) {
        if (!collider->IsActive() || collider->GetCategory() != category) continue;

        Vector3 min, max;
        collider->GetBounds(min, max);
        Vector3 center = (min + max) * 0.5f;

        float distance = (center - position).length();
        if (distance < minDistance) {
            minDistance = distance;
            nearest = collider;
        }
    }

    return nearest;
}
