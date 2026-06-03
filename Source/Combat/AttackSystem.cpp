// ========== AttackSystem.cpp  ==========
#include "AttackSystem.h"
#include "Collision\BoxCollider.h"
#include "Collision\SphereCollider.h"
#include "Collision\ArcCollider.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <algorithm>

void AttackSystem::Init() {
}

void AttackSystem::Update() {

      float deltaTime = Manager::GetDeltaTime(); // 60FPS
    
    for (auto it = m_TimedColliders.begin(); it != m_TimedColliders.end();) {
        it->currentAge += deltaTime;
        
        if (it->currentAge >= it->lifetime) {
            // 销毁过期的碰撞体
            if (it->collider && !it->collider->GetDestroy()) {
                it->collider->SetDestroy();
            }
            it = m_TimedColliders.erase(it);
        } else {
            ++it;
        }
    }
}

void AttackSystem::Release() {

    for (auto& timedCollider : m_TimedColliders) {
        if (timedCollider.collider && !timedCollider.collider->GetDestroy()) {
            timedCollider.collider->SetDestroy();
        }
    }
    m_TimedColliders.clear();
}

void AttackSystem::TriggerAttack(const AttackConfig& config, Vector3 position, Vector3 direction) {

    switch (config.colliderType) {
    case ColliderType::BOX:
        CreateBoxAttack(config, position, direction);
        break;
    case ColliderType::SPHERE:
        CreateSphereAttack(config, position, direction);
        break;
    case ColliderType::ARC:
        CreateArcAttack(config, position, direction);
        break;
    default:
        break;
    }
}

void AttackSystem::CreateBoxAttack(const AttackConfig& config, Vector3 position, Vector3 direction) {
    BoxCollider* boxCollider = Manager::GetScene()->AddGameObject<BoxCollider>(1);
    if (!boxCollider) {
        return;
    }

    // 设置碰撞体属性
    boxCollider->SetCategory(ColliderCategory::DAMAGE);

    boxCollider->SetPosition(position + config.offset);

    boxCollider->SetSize(config.size);
    boxCollider->SetTrigger(true);

    // 设置碰撞目标
    boxCollider->AddCollisionCategory(ColliderCategory::PHYSICS);

    // 设置碰撞回调
    boxCollider->SetOnTriggerEnter(CreateCollisionCallback(config));

    // 添加到活跃列表
    m_TimedColliders.emplace_back(boxCollider, config.duration);
    Vector3 finalPosition = position + config.offset;

    // 计算碰撞体边界
    Vector3 halfSize = config.size * 0.5f;
    Vector3 minBounds = finalPosition - halfSize;
    Vector3 maxBounds = finalPosition + halfSize;

}

void AttackSystem::CreateSphereAttack(const AttackConfig& config, Vector3 position, Vector3 direction) {
    SphereCollider* sphereCollider = Manager::GetScene()->AddGameObject<SphereCollider>(1);
    if (!sphereCollider) {
        return;
    }

    sphereCollider->SetCategory(ColliderCategory::DAMAGE);
    sphereCollider->SetPosition(position + config.offset);
    sphereCollider->SetRadius(config.radius);
    sphereCollider->SetTrigger(true);
    sphereCollider->AddCollisionCategory(ColliderCategory::PHYSICS);
    sphereCollider->SetOnTriggerEnter(CreateCollisionCallback(config));

    // 使用统一的定时管理
    m_TimedColliders.emplace_back(sphereCollider, config.duration);
}

void AttackSystem::CreateArcAttack(const AttackConfig& config, Vector3 position, Vector3 direction) {
    ArcCollider* arcCollider = Manager::GetScene()->AddGameObject<ArcCollider>(1);
    if (!arcCollider) {
        return;
    }

    arcCollider->SetCategory(ColliderCategory::DAMAGE);
    arcCollider->SetPosition(position + config.offset);
    arcCollider->SetRadius(config.radius);
    arcCollider->SetAngle(config.angle);

    direction.y = 0.0f;
    if (direction.length() > 0.1f) {
        direction.normalize();
        arcCollider->SetDirection(direction);
    }
    else {
        arcCollider->SetDirection(Vector3(0, 0, 1));
    }

    arcCollider->SetTrigger(true);
    arcCollider->AddCollisionCategory(ColliderCategory::PHYSICS);
    arcCollider->SetOnTriggerEnter(CreateCollisionCallback(config));

    // 使用统一的定时管理
    m_TimedColliders.emplace_back(arcCollider, config.duration);
}

std::function<void(const CollisionData&)> AttackSystem::CreateCollisionCallback(const AttackConfig& config) {
    return [this, config](const CollisionData& data) {
        // 调用伤害回调
        if (m_DamageCallback) {
            m_DamageCallback(data.other, config.damage, config.name);
        }
        };
}

