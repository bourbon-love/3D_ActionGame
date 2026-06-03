#include "EliteEnemy.h"

#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\manager.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"

#include "MapFramework\AreaConfig.h"

#include "FrameWork\player.h"
#include "FrameWork\polygon.h"
#include "TerrainOBJ\shadow.h"
#include "UI\healthBar.h"
#include "Collision\SphereCollider.h"
#include "MapFramework\Terrain.h"

#include "Animation\animationModel.h"
#include "FrameWork\modelRenderer.h"
#include "EnemyModelManager.h"

#include "MapFramework\AreaManager.h"

#include <cstdlib>
#include <cmath>
#include "Enemy\EnemyConfig.h"


void Elite::Init() {

    // ========== 1. 先设置类型 ==========
    if (m_EliteVariant == EnemyVariant::SOLDIER_A) {  // 如果还未设置
        m_EliteVariant = EnemyVariant::ELITE_MUTANT;   // 使用默认值
    }

    m_EnemyVariant = m_EliteVariant;
    m_Category = EnemyCategory::ELITE;
    m_IsElite = true;


    // ========== 2. 调用基类初始化 ==========
    Enemy::Init();

    // ========== 3. 加载Elite模型 ==========
    LoadModelByVariant(m_EliteVariant);

    // ========== 4. 设置Elite属性 ==========
    m_MaxHealth = 200;
    m_CurrentHealth = m_MaxHealth;
    m_AttackDamage = 30;
    m_MoveSpeed = 0.025f;
    m_AttackRange = 2.0f;
    m_Armor = 10;

    // Elite专属成员
    m_IsEnraged = false;
    m_AttackCooldown = 0.0f;
    m_JumpAttackCooldown = 0.0f;
    m_LastAttackTime = 0.0f;

    m_Scale = Vector3(0.03f, 0.03f, 0.03f);


    // ========== 5. 更新血条 ==========
    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
        m_HealthBar->SetScale({ 2.0f, 0.4f, 1.0f });
    }

    if (m_Shadow) {
        m_Shadow->SetScale({ 2.5f, 2.5f, 2.5f });
    }

    // ========== 6. 更新地形高度 ==========
    UpdateTerrainHeight();

    // ========== 7. 设置Elite碰撞体 ==========
    SetupEliteCollider();

}
void Elite::Draw() {
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y + XM_PI, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

    Renderer::SetWorldMatrix(world);
    m_AnimationModel->Draw();
}

void Elite::Update() {
    if (!m_AnimationModel) {
        return;
    }

    if (m_SpawnTimer > 0.0f) {
        m_SpawnTimer -= Manager::GetDeltaTime();
        return;
    }

    m_Shadow->SetPosition(m_Position);
    CheckEnrageState();

    UpdateAI();

    // 血条更新
    if (m_HealthBar) {
        Vector3 healthBarPos = m_Position;
        healthBarPos.y += 3.0f;
        m_HealthBar->SetPosition(healthBarPos);
    }

    if (m_CurrentHealth <= 0) {
        SetDestroy();
    }

    if (m_BodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 3.5f;

        m_BodyCollider->SetPosition(colliderPos);
    }
}
void Elite::Release() {
    m_AnimationModel = nullptr;
    m_Shadow->SetDestroy();

    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}

void Elite::SetupEliteCollider() {
    m_BodyCollider = Manager::GetScene()->AddGameObject<SphereCollider>(1);
    if (m_BodyCollider) {

        Vector3 colliderPos = m_Position;
        colliderPos.y += 3.5f;

        m_BodyCollider->SetCategory(ColliderCategory::PHYSICS);
        m_BodyCollider->SetRadius(1.2f);
        m_BodyCollider->SetPosition(colliderPos);
        m_BodyCollider->SetTrigger(false);
        m_BodyCollider->SetParentObject(this);

        m_BodyCollider->AddCollisionCategory(ColliderCategory::DAMAGE);
        m_BodyCollider->AddCollisionCategory(ColliderCategory::PROJECTILE);
        m_BodyCollider->AddCollisionCategory(ColliderCategory::PHYSICS);

        m_BodyCollider->SetOnCollisionEnter([this](const CollisionData& data) {
            if (data.category == ColliderCategory::PHYSICS) {
                Collider* otherCollider = dynamic_cast<Collider*>(data.other);
                if (otherCollider && otherCollider->GetParentObject()) {
                    GameObject* otherObject = otherCollider->GetParentObject();
                    if (otherObject && otherObject != this) {
                        Vector3 pushDirection = m_Position - otherObject->GetPosition();
                        pushDirection.y = 0.0f;

                        if (pushDirection.length() > 0.1f) {
                            pushDirection.normalize();
                            Vector3 pushForce = pushDirection * 0.1f;
                            m_Position += pushForce;
                        }
                    }
                }
            }
            });
    }
}

void Elite::SetEliteVariant(EnemyVariant variant) {
    if (variant != EnemyVariant::ELITE_MUTANT &&
        variant != EnemyVariant::ELITE_ASSASSIN) {
        return;
    }

    printf(" Elite::SetEliteVariant(%s)\n", GetEnemyVariantName(variant));

    m_EliteVariant = variant;
    m_EnemyVariant = variant;

    LoadModelByVariant(variant);

    /*if (!m_AnimationModel || m_EnemyVariant != variant) {
        LoadModelByVariant(variant);
    }*/

    // 根据精英类型设置特有属性
    switch (variant) {
    case EnemyVariant::ELITE_MUTANT:
        SetMaxHealth(200);
        m_AttackDamage = 35;
        m_MoveSpeed = 0.025f;
        break;

    case EnemyVariant::ELITE_ASSASSIN:
        SetMaxHealth(180);
        m_AttackDamage = 45;
        m_MoveSpeed = 0.035f;  // 刺客更快
        break;
    }
}
void Elite::CheckEnrageState() {
    float healthRatio = (float)m_CurrentHealth / (float)m_MaxHealth;

    if (healthRatio < 0.5f && !m_IsEnraged) {
        m_IsEnraged = true;
        m_MoveSpeed *= 1.5f;

    }
}

void Elite::UpdateAI()
{ 
    
    switch (m_AIBehavior) {
    case AIBehavior::ZONE_GUARD:
        UpdateZoneGuardAI();
        break;
    case AIBehavior::CHASE_PLAYER:
        UpdateChasePlayerAI();
        break;
    }

    // 精英特有：狂暴时速度加快
    if (m_IsEnraged) {
        // 已经在 UpdateZoneGuardAI 中使用 m_MoveSpeed
        // 可以在这里调整其他行为
    }
}


