// ========== Collider.cpp - 基类实现 ==========
#include "Collision\Collider.h"
#include "ColliderLineRenderer.h"
#include "Collision\ColliderManager.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"

bool Collider::s_ShowDebug = false;
SimpleLineRenderer* Collider::s_LineRenderer = nullptr;


void Collider::Init() {
    ColliderManager* manager = Manager::GetScene()->GetGameObject<ColliderManager>();
    if (manager) {
        manager->RegisterCollider(this);
    }
}

void Collider::Update() {
}

void Collider::Draw() {
    if (s_ShowDebug && s_LineRenderer && m_IsActive) {
        DrawDebugShape();
    }
}

void Collider::Release() {

    // 防止重复调用
    static std::set<Collider*> releasingColliders;

    if (releasingColliders.find(this) != releasingColliders.end()) {
        printf(" Collider::Release() - Already releasing this collider, skipping\n");
        return;
    }

    releasingColliders.insert(this);

    try {
        // 立即清除所有回调函数，防止在销毁过程中触发
        m_OnTriggerEnter = nullptr;
        m_OnTriggerExit = nullptr;
        m_OnCollisionEnter = nullptr;
        m_OnCollisionExit = nullptr;

        SetParentObject(nullptr);

        // 从碰撞管理器注销
        Scene* scene = Manager::GetScene();
        if (scene) {
            ColliderManager* manager = scene->GetGameObject<ColliderManager>();
            if (manager) {
                manager->UnregisterCollider(this);
            }
        }
    }
    catch (...) {
        printf(" Exception in Collider::Release()\n");
    }

    releasingColliders.erase(this);
}

void Collider::AddCollisionCategory(ColliderCategory category) {
    auto it = std::find(m_CollidesWith.begin(), m_CollidesWith.end(), category);
    if (it == m_CollidesWith.end()) {
        m_CollidesWith.push_back(category);
    }
}

void Collider::RemoveCollisionCategory(ColliderCategory category) {
    auto it = std::find(m_CollidesWith.begin(), m_CollidesWith.end(), category);
    if (it != m_CollidesWith.end()) {
        m_CollidesWith.erase(it);
    }
}

void Collider::AddIgnoreObject(GameObject* obj) {
    auto it = std::find(m_IgnoreList.begin(), m_IgnoreList.end(), obj);
    if (it == m_IgnoreList.end()) {
        m_IgnoreList.push_back(obj);
    }
}

void Collider::RemoveIgnoreObject(GameObject* obj) {
    auto it = std::find(m_IgnoreList.begin(), m_IgnoreList.end(), obj);
    if (it != m_IgnoreList.end()) {
        m_IgnoreList.erase(it);
    }
}

bool Collider::ShouldCollideWith(ColliderCategory category)const {
    return std::find(m_CollidesWith.begin(), m_CollidesWith.end(), category) != m_CollidesWith.end();
}

bool Collider::ShouldIgnore(GameObject* obj) const {
    return std::find(m_IgnoreList.begin(), m_IgnoreList.end(), obj) != m_IgnoreList.end();
}
