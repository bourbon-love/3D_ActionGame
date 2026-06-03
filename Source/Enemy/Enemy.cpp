#include "Enemy.h"

// ========== 基础系统 ==========
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\manager.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"

#include "MapFramework\AreaConfig.h"

// ========== 其他游戏对象 ==========
#include "FrameWork\player.h"
#include "FrameWork\polygon.h"
#include "TerrainOBJ\shadow.h"
#include "UI\healthBar.h"
#include "Collision\SphereCollider.h"
#include "MapFramework\Terrain.h"

// ========== 动画和模型 ==========
#include "Animation\animationModel.h"
#include "FrameWork\modelRenderer.h"
#include "EnemyModelManager.h"

// ========== 区域管理器==========
#include "MapFramework\AreaManager.h"
#include "Combat\CombatController.h"

// ========== 标准库 ==========
#include <cstdlib>
#include <cmath>
#include "FrameWork\GameManager.h"
#include "Enemy\EnemyConfig.h"
#include "EnemyManager.h"

void Enemy::Init() {
    // ========== 1. 初始化成员变量 ==========
    m_AnimationModel = nullptr;
    m_EnemyVariant = EnemyVariant::SOLDIER_A;  
    m_State = EnemyState::IDLE;  

    // ========== 2. 创建Shader ==========
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

    // ========== 3. 初始化物理参数 ==========
    float angle = (float)rand() / RAND_MAX * XM_2PI;
    float speed = 0.05f + (float)rand() / RAND_MAX * 0.02f;
    m_Velocity = Vector3(cosf(angle), 0.0f, sinf(angle)) * speed;
    m_Scale = { 0.02f, 0.02f, 0.02f };
    m_Frame = 0;

    // ========== 4. 创建阴影 ==========
    m_Shadow = Manager::GetScene()->AddGameObject<Shadow>(2);
    m_Shadow->SetScale({ 2.0f, 2.0f, 2.0f });

    // ========== 5. 初始化属性 ==========
    m_MaxHealth = 100;
    m_CurrentHealth = m_MaxHealth;
    m_AttackDamage = 10;
    m_MoveSpeed = 0.02f;
    m_Armor = 0;
    m_AttackRange = 1.0f;
    m_IsStunned = false;
    m_StunTimer = 0.0f;
    m_StunDuration = 0.0f;
    // ========== 6. 初始化AI参数 ==========
    m_AIBehavior = AIBehavior::ZONE_GUARD;
    m_SpawnPosition = Vector3(0, 0, 0);
    m_GuardRadius = 10.0f;
    m_AlertRadius = 5.0f;
    m_SpawnDelay = 0.0f;
    m_SpawnTimer = 0.0f;
    m_HasDetectedPlayer = false;
    m_WanderTarget = Vector3::Zero();
    m_WanderTimer = 0.0f;
    m_LastAttackTime = 0.0f;
    m_AttackCooldown = 1.5f;

    // ========== 7. 初始化巡逻参数 ==========
    m_PatrolType = PatrolType::NONE;
    m_PatrolCenter = Vector3(0, 0, 0);
    m_PatrolRadius = 5.0f;
    m_PatrolTarget = m_Position;
    m_PatrolTimer = 0.0f;
    m_PatrolForward = true;

    // ========== 8. 初始化标记 ==========
    m_IsGuardian = false;
    m_IsElite = false;
    m_Category = EnemyCategory::NORMAL;
    m_CanBeKnockbacked = true;
    // ========== 9. 初始化平滑移动参数 ==========
    m_TargetHeight = 0.0f;
    m_HeightSmoothSpeed = 15.0f;
    m_EnableHeightSmoothing = true;
    m_MovementSmoothSpeed = 5.0f;
    m_HeightDeadZone = 1.5f;
    m_StableHeight = m_Position.y;
    m_UseHeightDeadZone = true;
    m_FixedHeight = 4.0f;        
    m_UseFixedHeight = true;     
    // ========== 10. 创建血条 ==========
    m_HealthBar = Manager::GetScene()->AddGameObject<HealthBar>(2);
    m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    m_HealthBar->SetScale({ 1.5f, 0.3f, 1.0f });

    // ========== 11. 更新地形高度 ==========
    UpdateTerrainHeight();

    // ========== 12. 创建碰撞体 ==========
    SetupEnemyCollider();

    // ========== 13. 注册到管理器 ==========
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        enemyManager->RegisterEnemy(this);
    }

}
void Enemy::Draw() {

	Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

	Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

	Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);


	//Renderer::SetWorldViewProjection2D();

	//マトリクス設定
	XMMATRIX world, scale, rot, trans;
	scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
	rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y + XM_PI, m_Rotation.z);
	trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
	world = scale * rot * trans;

	Renderer::SetWorldMatrix(world);

    m_AnimationModel->Draw();
}

void Enemy::Update()
{
    if (m_SpawnTimer > 0.0f) {
        m_SpawnTimer -= Manager::GetDeltaTime();
        return;
    }

    if (m_IsStunned) {
        float deltaTime = Manager::GetDeltaTime();
        m_StunTimer -= deltaTime;

        if (m_StunTimer <= 0.0f) {
            m_IsStunned = false;
            m_StunTimer = 0.0f;
        }
        else {
            m_Shadow->SetPosition(m_Position);

            if (m_HealthBar) {
                Vector3 healthBarPos = m_Position;
                healthBarPos.y += m_IsElite ? 3.0f : 2.5f;
                m_HealthBar->SetPosition(healthBarPos);
            }

            if (m_BodyCollider) {
                Vector3 colliderPos = m_Position;
                colliderPos.y += 1.5f;
                m_BodyCollider->SetPosition(colliderPos);
            }

           

            return;  
        }
    }

    m_Shadow->SetPosition(m_Position);

    UpdateAI();

    if (m_UseFixedHeight) {
        m_Position.y = m_FixedHeight;
    }

    // 血条更新
    if (m_HealthBar) {
        Vector3 healthBarPos = m_Position;
        healthBarPos.y += m_IsElite ? 3.0f : 2.5f;
        m_HealthBar->SetPosition(healthBarPos);
    }

    if (m_CurrentHealth <= 0) {
        static float destroyDelay = 0.0f;
        destroyDelay += Manager::GetDeltaTime();

        if (destroyDelay >= 0.1f) {  // 延迟 0.1 秒
            SetDestroy();
            destroyDelay = 0.0f;
        }
    }

    if (m_BodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 1.5f;
        m_BodyCollider->SetPosition(colliderPos);
    }
}
void Enemy::Release() {

    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        enemyManager->UnregisterEnemy(this);
    }

    m_AnimationModel = nullptr;
 
	m_Shadow->SetDestroy();
	m_InputLayout->Release();
	m_VertexShader->Release();
	m_PixelShader->Release();
}

void Enemy::TakeDamage(int damage) {
    m_CurrentHealth -= damage;
    if (m_CurrentHealth < 0) m_CurrentHealth = 0;

    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    if (m_CurrentHealth <= 0) {
        m_HealthBar->SetDestroy();

        if (m_BodyCollider) {
            m_BodyCollider->SetParentObject(nullptr);
            m_BodyCollider->SetDestroy();
            m_BodyCollider = nullptr;
        }

        EnemyManager* enemyManager = EnemyManager::GetInstance();
        if (enemyManager) {
            enemyManager->OnEnemyKilled(this);
        }
    }
}
void Enemy::Heal(int amout)
{
	m_CurrentHealth += amout;
	if (m_CurrentHealth > m_MaxHealth) {
		m_CurrentHealth = m_MaxHealth;
	}

	if (m_HealthBar) {
		m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
	}
}

void Enemy::SetEnemyType(const std::string& type)
{
    if (type == "Goblin") {
        SetEnemyVariant(EnemyVariant::SOLDIER_A);
    }
    else if (type == "Orc") {
        SetEnemyVariant(EnemyVariant::SOLDIER_B);
    }
    else if (type == "Troll") {
        SetEnemyVariant(EnemyVariant::SOLDIER_C);
    }
    else if (type == "OrcChieftain") {
        SetEnemyVariant(EnemyVariant::ELITE_MUTANT);
        m_IsElite = true;
    }
    else if (type == "TrollWarlord") {
        SetEnemyVariant(EnemyVariant::ELITE_ASSASSIN);
        m_IsElite = true;
    }
    else if (type == "DemonLord") {
        SetEnemyVariant(EnemyVariant::BOSS_TITAN);
        m_IsElite = true;  
    }
    else {
        printf("unkonw enemytype: %s\n", type.c_str());
        SetEnemyVariant(EnemyVariant::SOLDIER_A);
    }
}

void Enemy::SetPatrolType(PatrolType type)
{
    m_PatrolType = type;

    printf(" SetPatrolType: %s\n", GetPatrolTypeName(type));

    if (type != PatrolType::NONE) {
        if (m_PatrolCenter.x == 0.0f && m_PatrolCenter.z == 0.0f) {
            m_PatrolCenter = m_Position;
        }
    }
}

void Enemy::SetPatrolCenter(const Vector3& center)
{
    m_PatrolCenter = center;
    if (center.x == 0.0f && center.z == 0.0f) {
    }
}

void Enemy::ApplyStun(float duration)
{
    m_IsStunned = true;
    m_StunTimer = duration;
    m_StunDuration = duration;
}

void Enemy::SetupEnemyCollider()
{
    m_BodyCollider = Manager::GetScene()->AddGameObject<SphereCollider>(1);
    if (m_BodyCollider) {
        m_BodyCollider->SetCategory(ColliderCategory::PHYSICS);
        m_BodyCollider->SetRadius(1.0f);

        Vector3 colliderPos = m_Position;
        colliderPos.y += 1.5f;
        m_BodyCollider->SetPosition(colliderPos);

        m_BodyCollider->SetActive(false);

        m_BodyCollider->SetTrigger(true);  

        m_BodyCollider->SetParentObject(this);

        m_BodyCollider->AddCollisionCategory(ColliderCategory::DAMAGE);
        m_BodyCollider->AddCollisionCategory(ColliderCategory::PROJECTILE);
        m_BodyCollider->AddCollisionCategory(ColliderCategory::PHYSICS);

        m_BodyCollider->SetOnTriggerEnter([this](const CollisionData& data) {
            if (data.category == ColliderCategory::PHYSICS) {
                Collider* otherCollider = dynamic_cast<Collider*>(data.other);
                if (otherCollider && otherCollider->GetParentObject()) {
                    Enemy* otherEnemy = dynamic_cast<Enemy*>(otherCollider->GetParentObject());
                    if (otherEnemy && otherEnemy != this) {
                        Vector3 pushDirection = m_Position - otherEnemy->GetPosition();
                        pushDirection.y = 0.0f;
                        if (pushDirection.length() > 0.1f) {
                            pushDirection.normalize();
                            Vector3 pushForce = pushDirection * 0.05f;
                            m_Position += pushForce;
                        }
                    }
                }
            }
            });

        printf(" Enemy collider created (inactive, trigger mode)\n");
    }
}
void Enemy::SetEnemyVariant(EnemyVariant variant)
{
    if (m_AnimationModel == nullptr || m_EnemyVariant != variant) {
        LoadModelByVariant(variant);
    }
}

void Enemy::LoadModelByVariant(EnemyVariant variant) {
    printf(" Enemy::LoadModelByVariant(%d - %s)\n",
        (int)variant, GetEnemyVariantName(variant));

    m_EnemyVariant = variant;

    m_AnimationModel = EnemyModelManager::GetSharedModel(variant);

    if (!m_AnimationModel) {
        printf(" modelloaded fail - %s\n", GetEnemyVariantName(variant));
    }
}
void Enemy::ActivateCollider()
{
    if (m_BodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 1.5f;
        m_BodyCollider->SetPosition(colliderPos);

        // 激活碰撞体
        m_BodyCollider->SetActive(true);

        printf(" Enemy collider activated at (%.2f, %.2f, %.2f)\n",
            colliderPos.x, colliderPos.y, colliderPos.z);
    }
}
void Enemy::UpdateAI()
{
    switch (m_AIBehavior) {
    case AIBehavior::ZONE_GUARD:
        UpdateZoneGuardAI();
        break;
    case AIBehavior::CHASE_PLAYER:
        UpdateChasePlayerAI();
        break;
    case AIBehavior::PATROL:
        UpdatePatrolAI();
        break;

    }
}

void Enemy::UpdateZoneGuardAI()
{
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    Vector3 playerPos = player->GetPosition();
    float distanceToPlayer = Distance(m_Position, playerPos);

    std::string currentAnimation = "Idle";
    float originalY = m_Position.y;
    float deltaTime = Manager::GetDeltaTime();

    // 更新攻击计时器
    if (m_LastAttackTime > 0.0f) {
        m_LastAttackTime -= deltaTime;
        if (m_LastAttackTime < 0.0f) {
            m_LastAttackTime = 0.0f;
        }
    }

    if (!m_HasDetectedPlayer && distanceToPlayer <= m_AlertRadius) {
        m_HasDetectedPlayer = true;
    }

    if (m_HasDetectedPlayer) {
        const float ATTACK_DISTANCE = m_AttackRange + 0.5f;

        if (distanceToPlayer > ATTACK_DISTANCE) {
            // Chase
            Vector3 toPlayer = playerPos - m_Position;
            toPlayer.y = 0.0f;
            toPlayer.normalize();

            m_Position += toPlayer * m_MoveSpeed;
            m_Position.y = originalY;

            m_Rotation.y = atan2f(toPlayer.x, toPlayer.z) + XM_PI;
            currentAnimation = "ManWalking";
            m_HasHitThisAttack = false;
        }
        else {
            // Attack
            Vector3 toPlayer = playerPos - m_Position;
            toPlayer.y = 0.0f;
            toPlayer.normalize();
            m_Rotation.y = atan2f(toPlayer.x, toPlayer.z) + XM_PI;

            //  检查攻击冷却
            if (m_LastAttackTime <= 0.0f) {
                currentAnimation = "Punch";

                // 攻击判定
                if (m_Frame >= 30 && m_Frame <= 40 && !m_HasHitThisAttack) {
                    player->TakeDamage(m_AttackDamage);
                    m_HasHitThisAttack = true;  
                    m_LastAttackTime = m_AttackCooldown;
                    printf("[Enemy] Hit player for %d damage!\n", m_AttackDamage);
                }
                if (m_Frame > 40) {
                    m_HasHitThisAttack = false;
                }
            }
            else {
                currentAnimation = "Idle";
                m_HasHitThisAttack = false;
            }
        }
    }
    else {
        currentAnimation = "Idle";
    }

    // Update animation
    m_Frame++;
    if (m_Frame > 120) {
        m_Frame = 0;
    }
    if (m_AnimationModel) {
        m_AnimationModel->Update(currentAnimation.c_str(), m_Frame);
    }
}

void Enemy::UpdateChasePlayerAI()
{
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    Vector3 playerPos = player->GetPosition();
    Vector3 direction = playerPos - m_Position;
    float distance = direction.length();

    std::string currentAnimation = "Idle";
    float originalY = m_Position.y;


    const float ATTACK_DISTANCE = m_AttackRange + 0.5f;

    if (distance > ATTACK_DISTANCE) {
        // 追击玩家
        direction.normalize();
        direction.y = 0.0f;

        // 平滑旋转
        float targetRotationY = atan2f(direction.x, direction.z) + XM_PI;
        float rotationSpeed = 0.1f;
        float currentY = m_Rotation.y;
        float deltaY = targetRotationY - currentY;

        if (deltaY > XM_PI) deltaY -= 2 * XM_PI;
        if (deltaY < -XM_PI) deltaY += 2 * XM_PI;

        m_Rotation.y = currentY + deltaY * rotationSpeed;

        // 移动
        m_Position += direction * m_MoveSpeed;
        m_Position.y = originalY;

        currentAnimation = "ManWalking";
    }
    else {
        // 攻击
        direction.normalize();
        m_Rotation.y = atan2f(direction.x, direction.z) + XM_PI;
        currentAnimation = "Punch";
    }

    // 更新动画
    m_Frame++;
    if (m_Frame > 120) {
        m_Frame = 0;
    }
    if (m_AnimationModel) {
        m_AnimationModel->Update(currentAnimation.c_str(), m_Frame);
    }
}
void Enemy::UpdateTerrainHeight()
{
    Vector3 currentPos = GetPosition();
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();

    if (terrain) {
        float terrainHeight = terrain->GetHeightAt(currentPos.x, currentPos.z);
        currentPos.y = terrainHeight + 1.0f;
        SetPosition(currentPos);

        // 更新高度平滑目标
        m_TargetHeight = terrainHeight + 1.0f;

        printf("  [Enemy::UpdateTerrainHeight] position: (%.1f, %.1f, %.1f) height: %.4f\n",
            currentPos.x, currentPos.y, currentPos.z, m_TargetHeight);
    }
    else {
        m_TargetHeight = currentPos.y;
    }
}
void Enemy::SetMaxHealth(int maxHealth) {
    m_MaxHealth = maxHealth;
    m_CurrentHealth = maxHealth;
    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }
}
void Enemy::SetHealth(int health) {
    m_CurrentHealth = health;
    if (m_HealthBar) m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
}

void Enemy::UpdatePatrolAI() {
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) return;

    Vector3 playerPos = player->GetPosition();
    float distanceToPlayer = Distance(m_Position, playerPos);

    std::string currentAnimation = "Idle";

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段1: 检测玩家
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (!m_HasDetectedPlayer && distanceToPlayer <= m_AlertRadius) {
        m_HasDetectedPlayer = true;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段2: 根据状态选择行为
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_HasDetectedPlayer) {
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 战斗模式: 追击/攻击玩家
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        const float ATTACK_DISTANCE = m_AttackRange + 0.5f;
        float originalY = m_Position.y;

        if (distanceToPlayer > ATTACK_DISTANCE) {
            // 追击
            Vector3 toPlayer = playerPos - m_Position;
            toPlayer.y = 0.0f;

            float len = toPlayer.length();
            if (len > 0.001f) {
                toPlayer = toPlayer / len;  // 手动归一化
            }

            m_Position += toPlayer * m_MoveSpeed;
            m_Position.y = originalY;
            m_Rotation.y = atan2f(toPlayer.x, toPlayer.z) + XM_PI;
            currentAnimation = "ManWalking";
        }
        else {
            // 攻击
            Vector3 toPlayer = playerPos - m_Position;
            toPlayer.y = 0.0f;

            float len = toPlayer.length();
            if (len > 0.001f) {
                toPlayer = toPlayer / len;
            }

            m_Rotation.y = atan2f(toPlayer.x, toPlayer.z) + XM_PI;
            currentAnimation = "Punch";
        }
    }
    else {
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 巡逻模式: 根据巡逻类型移动
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        switch (m_PatrolType) {
        case PatrolType::NONE:
            currentAnimation = "Idle"; 
            break;

        case PatrolType::CIRCLE:
            if (UpdateCirclePatrol()) {
                currentAnimation = "ManWalking";
            }
            else {
                currentAnimation = "Idle";
            }
            break;

        case PatrolType::LINE:
            if (UpdateLinePatrol()) {
                currentAnimation = "ManWalking";
            }
            else {
                currentAnimation = "Idle";
            }
            break;

        case PatrolType::RANDOM:
            if (UpdateRandomPatrol()) {
                currentAnimation = "ManWalking";
            }
            else {
                currentAnimation = "Idle";
            }
            break;
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新动画
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_Frame++;
    if (m_Frame > 120) {
        m_Frame = 0;
    }
    if (m_AnimationModel) {
        m_AnimationModel->Update(currentAnimation.c_str(), m_Frame);
    }
}

bool Enemy::UpdateCirclePatrol() {
    m_PatrolTimer += Manager::GetDeltaTime();

    // 圆形巡逻 - 绕中心点转圈
    float angle = m_PatrolTimer * 0.5f;  // 旋转速度（可调整）

    m_PatrolTarget.x = m_PatrolCenter.x + cosf(angle) * m_PatrolRadius;
    m_PatrolTarget.z = m_PatrolCenter.z + sinf(angle) * m_PatrolRadius;
    m_PatrolTarget.y = m_PatrolCenter.y;

    // 朝向目标移动（慢速）
    Vector3 direction = m_PatrolTarget - m_Position;
    direction.y = 0;  // 只在水平面移动

    float distance = direction.length();
    if (distance > 0.1f) {
        float len = direction.length();
        if (len > 0.001f) {
            direction = direction / len;
        }
        // 移动
        m_Position += direction * m_MoveSpeed  ;

        // 旋转朝向移动方向
        m_Rotation.y = atan2f(direction.x, direction.z) + XM_PI;

        return true;
    }
    return false;
}

bool Enemy::UpdateLinePatrol() {

    // 计算目标点（前进或后退）
    Vector3 direction = m_PatrolForward ? Vector3(1, 0, 0) : Vector3(-1, 0, 0);
    m_PatrolTarget = m_PatrolCenter + direction * m_PatrolRadius;

    // 朝向目标移动
    Vector3 toTarget = m_PatrolTarget - m_Position;
    toTarget.y = 0;

    float distance = toTarget.length();

    // 到达端点则掉头
    if (distance < 1.0f) {
        m_PatrolForward = !m_PatrolForward;
        return false;
    }

    // 手动归一化
    float len = toTarget.length();
    if (len > 0.001f) {
        toTarget = toTarget / len;
    }

    m_Position += toTarget * m_MoveSpeed ;

    // 旋转朝向
    m_Rotation.y = atan2f(toTarget.x, toTarget.z) + XM_PI;

    return true;
}

bool Enemy::UpdateRandomPatrol() {
    m_PatrolTimer += Manager::GetDeltaTime();

    // 每3秒选择一个新的随机目标
    if (m_PatrolTimer > 3.0f) {
        m_PatrolTimer = 0.0f;

        // 随机方向和距离
        float angle = ((float)rand() / RAND_MAX) * 3.14159f * 2.0f;
        float distance = ((float)rand() / RAND_MAX) * m_PatrolRadius;

        m_PatrolTarget.x = m_PatrolCenter.x + cosf(angle) * distance;
        m_PatrolTarget.z = m_PatrolCenter.z + sinf(angle) * distance;
        m_PatrolTarget.y = m_PatrolCenter.y;
    }

    // 朝向目标移动
    Vector3 toTarget = m_PatrolTarget - m_Position;
    toTarget.y = 0;

    float distance = toTarget.length();

    if (distance > 0.5f) {
        toTarget = toTarget.normalize();
        m_Position += toTarget * m_MoveSpeed;

        // 旋转朝向
        m_Rotation.y = atan2f(toTarget.x, toTarget.z) + XM_PI;

        return true;
    }

    return false;
}