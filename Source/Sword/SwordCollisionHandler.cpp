// ========== SwordCollisionHandler.cpp ==========

#include "SwordCollisionHandler.h"
#include "FlyingSword.h"
#include "Collision\BoxCollider.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "Enemy\enemy.h"
#include "FrameWork\player.h"
#include "Collision\Collider.h"
#include <cmath>
#include "Collision\ColliderManager.h"
#include "Combat\CameraShake.h"
#include "Combat\HitPause.h"

SwordCollisionHandler::SwordCollisionHandler(FlyingSword* sword)
    : m_Sword(sword), m_SwordCollider(nullptr)
{
    m_ColliderBaseSize = Vector3(0.2f, 0.2f, 1.5f);
    m_ColliderOffset = Vector3(0.0f, 0.0f, 0.75f);

    m_IsColliderActive = false;
    m_ColliderDamageMultiplier = 1.0f;
    m_CurrentAttackType = "idle";
    m_CurrentAttackDamage = 0;

    m_DamageResetTimer = 0.0f;
    m_DamageResetInterval = 0.1f;
}

SwordCollisionHandler::~SwordCollisionHandler() {
    printf("      -> SwordCollisionHandler destructor start\n");

    m_DamagedTargets.clear();

    if (m_SwordCollider) {
        printf("        -> Cleaning sword collider\n");

        try {
            m_SwordCollider->SetOnTriggerEnter(nullptr);
            m_SwordCollider->SetOnTriggerExit(nullptr);
            m_SwordCollider->SetOnCollisionEnter(nullptr);
            m_SwordCollider->SetOnCollisionExit(nullptr);

            m_SwordCollider->SetParentObject(nullptr);

            Scene* scene = Manager::GetScene();
            if (scene) {
                ColliderManager* manager = scene->GetGameObject<ColliderManager>();
                if (manager) {
                    manager->UnregisterCollider(m_SwordCollider);
                }
            }

            m_SwordCollider->SetDestroy();
            m_SwordCollider = nullptr;

            printf("        -> Sword collider cleaned successfully\n");
        }
        catch (...) {
            printf("        -> Exception cleaning sword collider\n");
            m_SwordCollider = nullptr;
        }
    }

    printf("      -> SwordCollisionHandler destructor complete\n");
}

void SwordCollisionHandler::Update(float deltaTime) {
    // 但只有 m_IsColliderActive 为 true 时才会调整攻击大小
    UpdateSwordCollider();

    if (m_DamageResetTimer > 0.0f) {
        m_DamageResetTimer -= deltaTime;
        if (m_DamageResetTimer <= 0.0f) {
            ResetDamageHistory();
        }
    }
}

void SwordCollisionHandler::SetupSwordCollider() {
    m_SwordCollider = Manager::GetScene()->AddGameObject<BoxCollider>(1);
    if (!m_SwordCollider) {
        printf("Failed to create sword collider\n");
        return;
    }

    m_SwordCollider->SetCategory(ColliderCategory::DAMAGE);
    m_SwordCollider->SetSize(m_ColliderBaseSize);
    m_SwordCollider->SetTrigger(true);

    if (m_Sword) {
        Vector3 swordPos = m_Sword->GetPosition();
        m_SwordCollider->SetPosition(swordPos + CalculateColliderOffset());
    }

    m_SwordCollider->AddCollisionCategory(ColliderCategory::PHYSICS);

    m_SwordCollider->SetOnTriggerEnter([this](const CollisionData& data) {
        this->OnSwordCollision(data);
        });

    m_SwordCollider->SetParentObject(m_Sword);

    //初始状态：碰撞体物理层面禁用
    m_SwordCollider->SetActive(false);
    m_IsColliderActive = false;

    printf("[SwordCollision] Sword collider setup complete (inactive)\n");
}

void SwordCollisionHandler::UpdateSwordCollider() {
    if (!m_SwordCollider || !m_Sword) return;

    // 位置始终同步
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 colliderWorldPos = swordPos + CalculateColliderOffset();
    m_SwordCollider->SetPosition(colliderWorldPos);

    Vector3 swordRotation = m_Sword->GetRotation();
    m_SwordCollider->SetRotation(swordRotation);

    // 只在激活时调整攻击大小
    if (m_IsColliderActive) {
        Vector3 attackSize = GetColliderSizeForAttack(m_CurrentAttackType);
        m_SwordCollider->SetSize(attackSize);
    }
}

void SwordCollisionHandler::ActivateColliderForAttack(const std::string& attackType, int damage) {
    if (!m_SwordCollider) {
        printf("[SwordCollision] ERROR: No sword collider to activate!\n");
        return;
    }

    // 更新攻击状态
    m_IsColliderActive = true;
    m_CurrentAttackType = attackType;
    m_CurrentAttackDamage = damage;

    // 重置伤害历史
    ResetDamageHistory();

    // 更新碰撞体大小
    Vector3 attackSize = GetColliderSizeForAttack(attackType);
    m_SwordCollider->SetSize(attackSize);

    // [FIX v2] 先同步位置，再启用碰撞体
    UpdateSwordCollider();
    m_SwordCollider->SetActive(true);

    printf("[SwordCollision] Collider ACTIVATED: type=%s, damage=%d, active=%s\n",
        attackType.c_str(), damage, m_SwordCollider->IsActive() ? "true" : "false");
}

void SwordCollisionHandler::DeactivateCollider() {
    if (!m_SwordCollider) return;

    bool wasActive = m_IsColliderActive;

    m_IsColliderActive = false;
    m_CurrentAttackType = "idle";
    m_CurrentAttackDamage = 0;

    m_SwordCollider->SetActive(false);

    // 恢复基础大小
    m_SwordCollider->SetSize(m_ColliderBaseSize);

    // 清理伤害历史
    ResetDamageHistory();

    if (wasActive) {
        printf("[SwordCollision] Collider DEACTIVATED\n");
    }
}

void SwordCollisionHandler::ResetDamageHistory() {
    m_DamagedTargets.clear();
}

bool SwordCollisionHandler::HasAlreadyDamaged(GameObject* target) const {
    for (GameObject* damagedTarget : m_DamagedTargets) {
        if (damagedTarget == target) {
            return true;
        }
    }
    return false;
}

void SwordCollisionHandler::AddToDamageHistory(GameObject* target) {
    m_DamagedTargets.push_back(target);
}

void SwordCollisionHandler::SafeCleanupCollider() {
    printf("        -> SafeCleanupCollider start\n");

    if (!m_SwordCollider) {
        printf("        -> No sword collider, returning\n");
        return;
    }

    printf("        -> Collider exists, starting cleanup\n");

    try {
        printf("        -> Step 1: Disabling collider\n");
        m_SwordCollider->SetActive(false);
        m_IsColliderActive = false;

        // 场景释放期间，SetOnTriggerEnter(nullptr) 会触发旧 lambda 的析构，
        // 而 lambda 捕获了 SwordCollisionHandler 的 this 指针，
        // 此时 this 可能处于半销毁状态，导致死锁或崩溃。
        // 碰撞体已经 SetActive(false) + UnregisterCollider + SetDestroy，
        // 回调永远不会再被调用，跳过清除是安全的。
        printf("        -> Step 1.5: SKIP clearing callbacks (prevents hang during shutdown)\n");

        printf("        -> Step 2: Clearing ParentObject\n");
        m_SwordCollider->SetParentObject(nullptr);

        // 从碰撞管理器注销，确保不再参与碰撞检测
        Scene* scene = Manager::GetScene();
        if (scene) {
            ColliderManager* manager = scene->GetGameObject<ColliderManager>();
            if (manager) {
                manager->UnregisterCollider(m_SwordCollider);
                printf("        -> Step 2.5: Unregistered from ColliderManager\n");
            }
        }

        printf("        -> Step 3: Setting destroy flag\n");
        m_SwordCollider->SetDestroy();

        printf("        -> Step 4: Setting pointer to null\n");
        m_SwordCollider = nullptr;

        printf("        -> All steps completed successfully\n");
    }
    catch (...) {
        printf("        -> Exception caught, setting pointer to null\n");
        m_SwordCollider = nullptr;
    }

    printf("        -> SafeCleanupCollider complete\n");
}

Vector3 SwordCollisionHandler::CalculateColliderOffset() const {
    if (!m_Sword) return Vector3::Zero();

    Vector3 localOffset = m_ColliderOffset;
    Vector3 swordRotation = m_Sword->GetRotation();
    float yaw = swordRotation.y;

    Vector3 worldOffset;
    worldOffset.x = localOffset.z * sinf(yaw) + localOffset.x * cosf(yaw);
    worldOffset.y = localOffset.y;
    worldOffset.z = localOffset.z * cosf(yaw) - localOffset.x * sinf(yaw);

    return worldOffset;
}

Vector3 SwordCollisionHandler::GetColliderSizeForAttack(const std::string& attackType) const {
    if (attackType == "thrust" || attackType == "thrust2") {
        return Vector3(0.4f, 0.4f, 2.2f);
    }
    else if (attackType == "uppercut") {
        return Vector3(0.6f, 1.8f, 1.2f);
    }
    else if (attackType == "sweep") {
        return Vector3(3.0f, 0.6f, 1.0f);
    }
    else if (attackType == "circle_sweep") {
        return Vector3(1.2f, 1.0f, 1.2f);
    }
    else if (attackType == "barrage_strike") {
        return Vector3(0.8f, 0.8f, 1.8f);
    }
    else {
        return m_ColliderBaseSize;
    }
}

void SwordCollisionHandler::OnSwordCollision(const CollisionData& data) {
    if (!m_IsColliderActive) {
        return;
    }

    if (m_CurrentAttackDamage <= 0) {
        return;
    }

    Enemy* enemy = nullptr;

    enemy = dynamic_cast<Enemy*>(data.other);
    if (!enemy) {
        Collider* collider = dynamic_cast<Collider*>(data.other);
        if (collider && collider->GetParentObject()) {
            enemy = dynamic_cast<Enemy*>(collider->GetParentObject());
        }
    }

    if (!enemy) return;

    if (HasAlreadyDamaged(enemy)) {
        return;
    }

    printf("[SwordCollision] HIT! enemy=%p, attack=%s, damage=%d\n",
        enemy, m_CurrentAttackType.c_str(), m_CurrentAttackDamage);

    ProcessEnemyHit(enemy);
    AddToDamageHistory(enemy);
    m_DamageResetTimer = m_DamageResetInterval;
}

void SwordCollisionHandler::ProcessEnemyHit(Enemy* enemy) {
    if (!enemy || !m_Sword) return;

    int finalDamage = (int)(m_CurrentAttackDamage * m_ColliderDamageMultiplier);
    enemy->TakeDamage(finalDamage);

    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 enemyPos = enemy->GetPosition();

    Vector3 knockbackDir = enemyPos - swordPos;
    knockbackDir.y = 0.0f;

    bool canKnockback = enemy->CanBeKnockbacked();

    if (canKnockback && knockbackDir.length() > 0.1f) {
        knockbackDir.normalize();

        float knockbackForce = 1.0f;
        Vector3 knockback = knockbackDir * knockbackForce;

        Vector3 newPos = enemyPos + knockback;
        enemy->SetPosition(newPos);
        enemy->ApplyStun(0.3f);

        CameraShake* cameraShake = Manager::GetScene()->GetGameObject<CameraShake>();
        if (cameraShake) {
            cameraShake->TriggerShake();
        }

        TriggerHitEffects(enemy->GetPosition());
    }
}

void SwordCollisionHandler::TriggerHitEffects(const Vector3& hitPosition) {
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (player) {
        player->TriggerHitEffects(hitPosition, m_CurrentAttackType);
    }
}

void SwordCollisionHandler::StaticOnTriggerEnter(void* userData, const CollisionData& data) {
    SwordCollisionHandler* handler = static_cast<SwordCollisionHandler*>(userData);
    if (handler) {
        handler->OnSwordCollision(data);
    }
}