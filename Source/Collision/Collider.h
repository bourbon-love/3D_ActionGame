// ========== Collider.h - 基类头文件 ==========
#pragma once
#include "FrameWork\gameObject.h"
#include <vector>
#include <functional>
#include <set>

// 碰撞体类型枚举
enum class ColliderType {
    BOX,
    SPHERE,
    CAPSULE,
    ARC,
    CYLINDER,
    PLANE
};

// 碰撞体用途分类
enum class ColliderCategory {
    DAMAGE,
    TRIGGER,
    PHYSICS,
    PLAYER,
    PICKUP,
    ENEMY_ATTACK,
    PROJECTILE
};

// 碰撞响应数据
struct CollisionData {
    class Collider* other;  
    Vector3 hitPoint;
    Vector3 hitNormal;
    float penetration;
    ColliderCategory category;
};

class ColliderManager;
class SimpleLineRenderer;

// 通用碰撞体基类
class Collider : public GameObject {
    friend class ColliderManager;

protected:
    ColliderType m_Type;
    ColliderCategory m_Category;
    bool m_IsActive;
    bool m_IsTrigger;

    std::vector<ColliderCategory> m_CollidesWith;
    std::vector<GameObject*> m_IgnoreList;

    std::function<void(const CollisionData&)> m_OnCollisionEnter;
    std::function<void(const CollisionData&)> m_OnCollisionExit;
    std::function<void(const CollisionData&)> m_OnTriggerEnter;
    std::function<void(const CollisionData&)> m_OnTriggerExit;

    static bool s_ShowDebug;
    static SimpleLineRenderer* s_LineRenderer;
    // 父对象引用
    GameObject* m_ParentObject;

public:
    Collider(ColliderType type, ColliderCategory category)
    : m_Type(type), m_Category(category), m_IsActive(true), m_IsTrigger(false), 
          m_ParentObject(nullptr) { }

    virtual ~Collider() = default;

    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;
    static std::set<Collider*> s_ReleasingColliders;
    // 基础设置
    void SetActive(bool active) { m_IsActive = active; }
    void SetTrigger(bool isTrigger) { m_IsTrigger = isTrigger; }
    void SetCategory(ColliderCategory category) { m_Category = category; }

    virtual void Activate() { SetActive(true); }
    virtual void Deactivate() { SetActive(false); }

    // 碰撞过滤
    void AddCollisionCategory(ColliderCategory category);
    void RemoveCollisionCategory(ColliderCategory category);
    void AddIgnoreObject(GameObject* obj);
    void RemoveIgnoreObject(GameObject* obj);

    // 回调设置
    void SetOnCollisionEnter(std::function<void(const CollisionData&)> callback) { m_OnCollisionEnter = callback; }
    void SetOnCollisionExit(std::function<void(const CollisionData&)> callback) { m_OnCollisionExit = callback; }
    void SetOnTriggerEnter(std::function<void(const CollisionData&)> callback) { m_OnTriggerEnter = callback; }
    void SetOnTriggerExit(std::function<void(const CollisionData&)> callback) { m_OnTriggerExit = callback; }

    // 获取器
    ColliderType GetType() const { return m_Type; }
    ColliderCategory GetCategory() const { return m_Category; }
    bool IsActive() const { return m_IsActive; }
    bool IsTrigger() const { return m_IsTrigger; }
    //设置和获取父对象
    void SetParentObject(GameObject* parent) { m_ParentObject = parent; }
    GameObject* GetParentObject() const { return m_ParentObject; }
    // 纯虚函数
    virtual bool CheckCollision(Collider* other, CollisionData& data) = 0;
    virtual void GetBounds(Vector3& min, Vector3& max) = 0;

    static void SetDebugDraw(bool enabled) { s_ShowDebug = enabled; }
    static bool IsDebugEnabled() { return s_ShowDebug; }  
    static void SetLineRenderer(SimpleLineRenderer* renderer) { s_LineRenderer = renderer; }

    bool ShouldCollideWith(ColliderCategory category) const;
    bool ShouldIgnore(GameObject* obj) const;

protected:
    virtual void DrawDebugShape() = 0;

};
