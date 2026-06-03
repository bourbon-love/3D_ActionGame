// bossEnemy.cpp 
#include "BossEnemy.h"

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
#include "Scene\result.h"

#include <cstdlib>
#include <cmath>
#include "Enemy\EnemyConfig.h"
#include "EnemyManager.h"
#include "UI/BossHealthBar.h"
#include "UI/BossDefenceBar.h"
#include  <algorithm>
#include "BossCombat/BossAttackPattern.h"
#include "BossCombat/AttackWarning.h"
#include "BossCombat/BossAttackSystem.h"
#include "BossCombat/ParryDebugIndicator.h"
#include "FrameWork/audio.h"

bool Boss::s_ParryDebugMode = false;


void Boss::Init() {
    // ========== 1. 先设置类型 ==========
    m_EnemyVariant = EnemyVariant::BOSS_TITAN;
    m_Category = EnemyCategory::BOSS;
    m_IsElite = true;

    // ========== 2. 调用基类初始化 ==========
    Enemy::Init();

    // 销毁普通血条
    if (m_HealthBar) {
        m_HealthBar->SetDestroy();
        m_HealthBar = nullptr;
    }

    // ========== 3. 加载Boss模型 ==========
    LoadModelByVariant(EnemyVariant::BOSS_TITAN);

    // ========== 4. 设置Boss专属属性 ==========
    m_MaxHealth = 800;
    m_CurrentHealth = m_MaxHealth;
	m_MaxDefense = 250;
	m_CurrentDefense = m_MaxDefense;
    m_AttackDamage = 80;
    m_MoveSpeed = 0.015f;
    m_AttackRange = 3.0f;
    m_Armor = 0;
    m_IsDefenseBroken = false;
    m_DefenseBreakTimer = 0.0f;
    m_DefenseBreakDuration = 3.0f;
    m_IsPositionLocked = false;
    m_LockedPosition = Vector3::Zero();
    // ========== 5. 设置AI参数 ==========
    m_AlertRadius = 15.0f;
    m_HasDetectedPlayer = false;
    m_CanBeKnockbacked = false;
    // Boss阶段
    m_CurrentPhase = BossPhase::PHASE_1;
    m_PhaseTimer = 0.0f;
    m_IsCharging = false;
    m_ChargeTimer = 0.0f;

    // 死亡相关
    m_VictoryTimer = 0.0f;
    m_IsDying = false;
    m_DeathStartY = 0.0f;
    m_Scale = Vector3(0.04f, 0.04f, 0.04f);

    // ========== 6. 动画混合初始化 ==========
    m_CurrentAnimation = "Idle";
    m_PreviousAnimation = "Idle";
    m_PreviousFrame = 0;
    m_BlendTimer = 0.0f;
    m_BlendDuration = 0.3f;
    m_IsBlending = false;
    m_IsInParryWindow = false;
    // 缓存动画时长
    if (m_AnimationModel) {
        m_AnimationDurations["Death"] = m_AnimationModel->GetAnimationDuration("Death");
        m_AnimationDurations["ManWalking"] = m_AnimationModel->GetAnimationDuration("ManWalking");
        m_AnimationDurations["Idle"] = m_AnimationModel->GetAnimationDuration("Idle");
        m_DeathAnimFrameCount = m_AnimationModel->GetAnimationFrameCount("Death");
        m_DeathAnimCurrentFrame = 0;

    }

    // ========== 7. 创建Boss血条 ==========
    if (m_Shadow) {
        m_Shadow->SetScale({ 4.0f, 4.0f, 4.0f });
    }

    m_BossHealthBar = Manager::GetScene()->AddGameObject<BossHealthBar>(4);
    if (m_BossHealthBar) {
        m_BossHealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
        m_BossHealthBar->SetBossName("TITAN BOSS");
		m_BossHealthBar->Hide();
    }
	m_BossDefenceBar = Manager::GetScene()->AddGameObject<BossDefenceBar>(4);
    if (m_BossDefenceBar) {
        m_BossDefenceBar->SetDefense(m_CurrentDefense, m_MaxDefense);
		m_BossDefenceBar->SetBossName("TITAN BOSS");
		m_BossDefenceBar->Hide();
	}
    // ========== 8.  创建攻击系统并注册攻击 ==========
    m_AttackSystem = std::make_unique<BossAttackSystem>(this);
    RegisterAttacks();

    // ========== 9. 更新地形高度 ==========
    UpdateTerrainHeight();

    // ========== 10. 设置Boss碰撞体 ==========
    SetupBossCollider();

    m_ParryIndicator = Manager::GetScene()->AddGameObject<ParryDebugIndicator>(3);
    if (m_ParryIndicator) {
        Vector3 indicatorPos = m_Position;
        indicatorPos.y += 15.0f;  // Boss头顶上方
        m_ParryIndicator->SetPosition(indicatorPos);
        m_ParryIndicator->Hide();
    }

	m_BossBGM = new Audio();
	m_BossBGM->Load("asset/audio/battleBGM.wav");
	m_BossBGM->SetVolume(0.1f);
	m_IsBossBGMPlaying = false;
}

void Boss::Draw() {
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);

    float phaseRotation = 0.0f;
    if (m_CurrentPhase == BossPhase::PHASE_3) {
        phaseRotation = sinf(m_PhaseTimer * 2.0f) * 0.1f;
    }
    float deathFade = 1.0f;
    if (m_IsDying) {
        deathFade = 1.0f - (m_VictoryTimer / 3.0f);
        deathFade = fmaxf(deathFade, 0.0f);
    }
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x + phaseRotation, m_Rotation.y + XM_PI, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;


 

    Renderer::SetWorldMatrix(world);

    MATERIAL material = {};

    //if (s_ParryDebugMode && m_IsInParryWindow) {
    //    material.Diffuse = XMFLOAT4(1.5f, 0.3f, 0.3f, 1.0f);   // 偏红
    //    material.Ambient = XMFLOAT4(1.0f, 0.2f, 0.2f, 1.0f);
    //    material.Emission = XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f);  // 红色发光
    //    material.TextureEnable = false;
    //}
    //else 
    if (m_IsDying) {
        float deathProgress = m_VictoryTimer / 3.0f;
        float brightness = 1.0f - deathProgress * 0.7f;

        MATERIAL material = {};
        material.Diffuse = XMFLOAT4(brightness, brightness, brightness, 1.0f);
        material.Ambient = XMFLOAT4(brightness * 0.3f, brightness * 0.3f, brightness * 0.3f, 1.0f);
        material.Emission = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
        material.TextureEnable = true;

        Renderer::SetMaterial(material);
    }
    else {
        MATERIAL material = {};
        material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
        material.Ambient = XMFLOAT4(0.5f, 0.5f, 0.5f, 1.0f);
        material.Emission = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
        material.TextureEnable = true;

        Renderer::SetMaterial(material);
    }
    m_AnimationModel->Draw();
}

void Boss::Update() {
    if (!m_AnimationModel) {
        return;
    }

    // 位置锁定处理
    if (m_IsPositionLocked) {
        m_Position = m_LockedPosition;
    }

    // 出生保护期
    if (m_SpawnTimer > 0.0f) {
        m_SpawnTimer -= Manager::GetDeltaTime();
        return;
    }

    m_Shadow->SetPosition(m_Position);
    m_PhaseTimer += Manager::GetDeltaTime();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 死亡处理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsDying) {
        UpdateDeathSequence(Manager::GetDeltaTime());
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 破防处理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsDefenseBroken) {
        UpdateDefenseBreak(Manager::GetDeltaTime());
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 攻击系统更新
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_AttackSystem) {
        m_AttackSystem->Update(Manager::GetDeltaTime());
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 正常AI逻辑
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    UpdateBossPhase();

    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (!player) {
        // 没有玩家时播放待机动画
        m_Frame++;
        if (m_Frame > 120) m_Frame = 0;
        if (m_AnimationModel) {
            m_AnimationModel->Update("Idle", m_Frame);
        }
        return;
    }

    // 距离计算
    Vector3 direction = player->GetPosition() - m_Position;
    float distance = direction.length();
    // 玩家检测
    UpdatePlayerDetection(player);

    if (!m_HasDetectedPlayer) {
        SwitchAnimation("Idle");

        // 动画状态更新
        UpdateAnimationState();
        UpdateUIAndColliders();
        return;  
    }

    // 动画混合更新
    if (m_IsBlending) {
        m_BlendTimer += Manager::GetDeltaTime();
        if (m_BlendTimer >= m_BlendDuration) {
            m_IsBlending = false;
        }
    }

    //  只有检测到玩家后才执行移动和攻击逻辑
    bool isAttacking = (m_AttackSystem && m_AttackSystem->IsAttacking());
    bool isInCombo = (m_AttackSystem && m_AttackSystem->IsInCombo());

    if (!isAttacking&& !isInCombo) {
        float minDistance = 3.5f;
        switch (m_CurrentPhase) {
        case BossPhase::PHASE_2: minDistance = 3.0f; break;
        case BossPhase::PHASE_3: minDistance = 2.5f; break;
        }

        if (distance > minDistance) {
            UpdateMovement(player, distance);
        }
        else if (m_AttackSystem->CanAttack()) {
            UpdateAttackLogic(player, distance);
        }
        else {
            SwitchAnimation("Idle");
        }
    }

    // 动画状态更新
    UpdateAnimationState();
    UpdateUIAndColliders();

   
}
void Boss::Release() {
    printf("[Boss] Release() START\n");

    if (m_BossBGM) {
        if (m_IsBossBGMPlaying) {
			m_BossBGM->Play(false); // 停止播放
            m_IsBossBGMPlaying = false;
        }
        m_BossBGM->Uninit();
        delete m_BossBGM;
        m_BossBGM = nullptr;
    }

    m_AnimationModel = nullptr;
    m_AttackSystem.reset();
    // 阴影
    if (m_Shadow && !m_Shadow->GetDestroy()) {
        m_Shadow->SetDestroy();
    }

    //  Boss血条（已经在Update中销毁，这里做二次检查）
    if (m_BossHealthBar) {
        if (!m_BossHealthBar->GetDestroy()) {
            printf("[Boss] Cleaning up BossHealthBar in Release()\n");
            m_BossHealthBar->Hide();
            m_BossHealthBar->SetDestroy();
        }
        m_BossHealthBar = nullptr;
    }
    if (m_BossDefenceBar) {
        if (!m_BossDefenceBar->GetDestroy()) {
        printf("[Boss] Cleaning up BossDefenceBar in Release()\n");
        m_BossDefenceBar->Hide();
        m_BossDefenceBar->SetDestroy();
		}
		m_BossDefenceBar = nullptr;
	}

    // 普通血条（防御性检查）
    if (m_HealthBar) {
        if (!m_HealthBar->GetDestroy()) {
            m_HealthBar->SetDestroy();
        }
        m_HealthBar = nullptr;
    }

    // 碰撞体
    if (m_BodyCollider) {
        if (!m_BodyCollider->GetDestroy()) {
            m_BodyCollider->SetParentObject(nullptr);
            m_BodyCollider->SetDestroy();
        }
        m_BodyCollider = nullptr;
    }
    if (m_ParryIndicator) {
        if (!m_ParryIndicator->GetDestroy()) {
            m_ParryIndicator->SetDestroy();
        }
        m_ParryIndicator = nullptr;
    }
    

    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();

    printf("[Boss] Release() COMPLETE\n");
}

void Boss::SetupBossCollider() {
    m_BodyCollider = Manager::GetScene()->AddGameObject<SphereCollider>(1);
    if (m_BodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 1.5f;

        m_BodyCollider->SetCategory(ColliderCategory::PHYSICS);
        m_BodyCollider->SetRadius(3.0f);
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
                            Vector3 pushForce = pushDirection * 0.2f;
                            m_Position += pushForce;
                        }
                    }
                }
            }
            });
    }
}

void Boss::TakeDamage(int damage) {
    if (m_IsDying) return;  // 死亡中不再受伤

    printf("[Boss] Incoming damage: %d\n", damage);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检查防御是否破碎
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsDefenseBroken) {
        printf("[Boss] Defense is BROKEN - taking FULL damage to health!\n");

        //防御破碎时,100%伤害到生命值
        int oldHealth = m_CurrentHealth;
        m_CurrentHealth -= damage;
        if (m_CurrentHealth < 0) m_CurrentHealth = 0;

        printf("[Boss] Health: %d -> %d (-%d)\n",
            oldHealth, m_CurrentHealth, damage);

        // 更新血条
        if (m_BossHealthBar && !m_BossHealthBar->GetDestroy()) {
            m_BossHealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
        }

        // 检查死亡
        if (m_CurrentHealth <= 0 && !m_IsDying) {
            TriggerDeath();
        }

        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 防御未破碎: 90%到防御, 10%到生命
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    int defenseDamage = (int)(damage * 0.9f);  // 90%
    int healthDamage = (int)(damage * 0.1f);   // 10%

    // 至少1点伤害
    if (defenseDamage < 1) defenseDamage = 1;
    if (healthDamage < 1) healthDamage = 1;

    printf("[Boss] Damage split: %d total -> %d defense (90%%) + %d health (10%%)\n",
        damage, defenseDamage, healthDamage);

    // 应用防御伤害
    int oldDefense = m_CurrentDefense;
    m_CurrentDefense -= defenseDamage;

    printf("[Boss] Defense: %d -> %d\n", oldDefense, m_CurrentDefense);

    // 检查防御是否破碎
    if (m_CurrentDefense <= 0) {
        m_CurrentDefense = 0;


        m_IsDefenseBroken = true;
        m_DefenseBreakTimer = 0.0f;

        // 取消当前攻击
        if (m_AttackSystem) {
            m_AttackSystem->CancelCurrentAttack();
        }

        // 播放破防动画
        SwitchAnimation("Idle");

        // 显示破防特效
        if (m_ParryIndicator) {
            m_ParryIndicator->Show();
        }
    }

    // 应用生命伤害
    int oldHealth = m_CurrentHealth;
    m_CurrentHealth -= healthDamage;
    if (m_CurrentHealth < 0) m_CurrentHealth = 0;

    printf("[Boss] Health: %d -> %d\n", oldHealth, m_CurrentHealth);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新UI
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_BossHealthBar && !m_BossHealthBar->GetDestroy()) {
        m_BossHealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    if (m_BossDefenceBar && !m_BossDefenceBar->GetDestroy()) {
        m_BossDefenceBar->SetDefense(m_CurrentDefense, m_MaxDefense);
    }


    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检查死亡
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CurrentHealth <= 0 && !m_IsDying) {
        TriggerDeath();
    }
}

void Boss::OnParried(int postureDamage)
{
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 // 1. 取消当前攻击
 // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 2. 造成防御伤害
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    int oldDefense = m_CurrentDefense;
    m_CurrentDefense -= postureDamage;

    if (m_CurrentDefense < 0) {
        m_CurrentDefense = 0;
    }



    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 检查防御是否破碎
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CurrentDefense <= 0 && !m_IsDefenseBroken) {

        m_IsDefenseBroken = true;
        m_DefenseBreakTimer = 0.0f;

        SwitchAnimation("Idle");

        if (m_ParryIndicator) {
            m_ParryIndicator->Show();
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 4. 更新UI
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_BossDefenceBar && !m_BossDefenceBar->GetDestroy()) {
        m_BossDefenceBar->SetDefense(m_CurrentDefense, m_MaxDefense);
    }
    if (m_CurrentDefense <= 0 && !m_IsDefenseBroken) {
        if (m_AttackSystem) {
            m_AttackSystem->CancelCurrentAttack();  
        }
    }
}

void Boss::TriggerDeath() {
    m_IsDying = true;
    m_VictoryTimer = 0.0f;
    m_DeathStartY = m_Position.y;
    m_DeathAnimCurrentFrame = 0;

    if(m_BossBGM && m_IsBossBGMPlaying) {
        m_BossBGM->Play(false); // 停止播放
        m_IsBossBGMPlaying = false;
	}
    // 禁用碰撞体
    if (m_BodyCollider && !m_BodyCollider->GetDestroy()) {
        m_BodyCollider->SetActive(false);
    }

    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        enemyManager->OnEnemyKilled(this);
    }

   
}

void Boss::UpdateBossPhase() {
    float healthRatio = (float)m_CurrentHealth / (float)m_MaxHealth;
    BossPhase newPhase = m_CurrentPhase;

    if (healthRatio > 0.7f) {
        newPhase = BossPhase::PHASE_1;
    }
    else if (healthRatio > 0.3f) {
        newPhase = BossPhase::PHASE_2;
    }
    else {
        newPhase = BossPhase::PHASE_3;
    }

    if (newPhase != m_CurrentPhase) {
        m_CurrentPhase = newPhase;

        if (m_CurrentPhase == BossPhase::PHASE_1) {
            // 进入第一阶段，自动开启
            s_ParryDebugMode = true;
        }
        else {
            // 离开第一阶段，自动关闭
            s_ParryDebugMode = false;
        }
    }
}


void Boss::SwitchAnimation(const std::string& newAnimation) {
    if (m_CurrentAnimation == newAnimation) {
        return;  // 相同动画不切换
    }

    // 保存当前状态作为混合源
    m_PreviousAnimation = m_CurrentAnimation;
    m_PreviousFrame = m_Frame;

    // 设置新动画
    m_CurrentAnimation = newAnimation;
    m_Frame = 0;

    // 启动混合
    m_IsBlending = true;
    m_BlendTimer = 0.0f;

    printf("[Boss] Blending from '%s' to '%s'\n",
        m_PreviousAnimation.c_str(), newAnimation.c_str());
}

bool Boss::IsAlive() const
{
    return !m_IsDying && m_CurrentHealth > 0;
}

void Boss::RegisterAttacks() {
    if (!m_AttackSystem || !m_AnimationModel) return;

    printf("\n=== Registering Boss Attacks ===\n");

    // 获取动画时长
    float attack1Duration = m_AnimationModel->GetAnimationDuration("Attack1");
    float jumpAttackDuration = m_AnimationModel->GetAnimationDuration("Attack3");
    float swipingDuration = m_AnimationModel->GetAnimationDuration("Swiping");
    float kickDuration = m_AnimationModel->GetAnimationDuration("AttackKick");
    float attack3Duration = m_AnimationModel->GetAnimationDuration("Attack3");
    float punchDuration = m_AnimationModel->GetAnimationDuration("Punch");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 【阶段1】基础单次攻击
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    // 1. 普通右手攻击
    AttackConfig normalSlash;
    normalSlash.animationName = "Attack1";
    normalSlash.telegraphDuration = attack1Duration * 0.25f;
    normalSlash.windupDuration = attack1Duration * 0.20f;
    normalSlash.activeDuration = attack1Duration * 0.25f;
    normalSlash.recoveryDuration = attack1Duration * 0.30f;
    normalSlash.damage = 50;
    normalSlash.range = 4.0f;
    normalSlash.angle = 90.0f;
    normalSlash.warningColor = Vector3(1.0f, 0.0f, 0.0f);
    normalSlash.warningShape = WarningShape::CONE;
    normalSlash.canBeParried = true;
    normalSlash.canBeDodged = true;
    normalSlash.parryWindowStart = 0.3f;
    normalSlash.parryWindowEnd = 0.6f;
    normalSlash.isCombo = false;  //  单次攻击
    m_AttackSystem->RegisterAttack("NormalSlash", normalSlash);

    // 2. 快速拳
    AttackConfig quickPunch;
    quickPunch.animationName = "Punch";
    quickPunch.telegraphDuration = punchDuration * 0.15f;
    quickPunch.windupDuration = punchDuration * 0.10f;
    quickPunch.activeDuration = punchDuration * 0.35f;
    quickPunch.recoveryDuration = punchDuration * 0.40f;
    quickPunch.damage = 30;
    quickPunch.range = 3.0f;
    quickPunch.angle = 70.0f;
    quickPunch.warningColor = Vector3(1.0f, 0.8f, 0.3f);
    quickPunch.warningShape = WarningShape::CONE;
    quickPunch.canBeParried = true;
    quickPunch.canBeDodged = true;
    quickPunch.parryWindowStart = 0.4f;
    quickPunch.parryWindowEnd = 0.8f;
    quickPunch.isCombo = false;
    m_AttackSystem->RegisterAttack("QuickPunch", quickPunch);

    // 3. 快速踢击
    AttackConfig fastKick;
    fastKick.animationName = "AttackKick";
    fastKick.telegraphDuration = kickDuration * 0.20f;
    fastKick.windupDuration = kickDuration * 0.15f;
    fastKick.activeDuration = kickDuration * 0.30f;
    fastKick.recoveryDuration = kickDuration * 0.35f;
    fastKick.damage = 40;
    fastKick.range = 3.5f;
    fastKick.angle = 60.0f;
    fastKick.warningColor = Vector3(1.0f, 0.6f, 0.0f);
    fastKick.warningShape = WarningShape::CONE;
    fastKick.canBeParried = true;
    fastKick.canBeDodged = true;
    fastKick.parryWindowStart = 0.35f;
    fastKick.parryWindowEnd = 0.70f;
    fastKick.isCombo = false;
    m_AttackSystem->RegisterAttack("FastKick", fastKick);

    // 4. 左手重击
    AttackConfig heavySwipe;
    heavySwipe.animationName = "Swiping";
    heavySwipe.telegraphDuration = swipingDuration * 0.35f;
    heavySwipe.windupDuration = swipingDuration * 0.25f;
    heavySwipe.activeDuration = swipingDuration * 0.20f;
    heavySwipe.recoveryDuration = swipingDuration * 0.20f;
    heavySwipe.damage = 80;
    heavySwipe.range = 4.5f;
    heavySwipe.angle = 120.0f;
    heavySwipe.warningColor = Vector3(1.0f, 0.2f, 0.0f);
    heavySwipe.warningShape = WarningShape::CONE;
    heavySwipe.canBeParried = true;
    heavySwipe.canBeDodged = true;
    heavySwipe.parryWindowStart = 0.2f;
    heavySwipe.parryWindowEnd = 0.4f;
    heavySwipe.isCombo = false;
    m_AttackSystem->RegisterAttack("HeavySwipe", heavySwipe);

    // 5. 砸地范围攻击
    AttackConfig groundSlam;
    groundSlam.animationName = "Attack3";
    groundSlam.telegraphDuration = attack3Duration * 0.30f;
    groundSlam.windupDuration = attack3Duration * 0.20f;
    groundSlam.activeDuration = attack3Duration * 0.30f;
    groundSlam.recoveryDuration = attack3Duration * 0.20f;
    groundSlam.damage = 60;
    groundSlam.range = 5.0f;
    groundSlam.angle = 360.0f;
    groundSlam.warningColor = Vector3(1.0f, 0.5f, 0.0f);
    groundSlam.warningShape = WarningShape::CONE;
    groundSlam.canBeParried = false;
    groundSlam.canBeDodged = true;
    groundSlam.isCombo = false;
    m_AttackSystem->RegisterAttack("GroundSlam", groundSlam);

    float slamDuration = m_AnimationModel->GetAnimationDuration("Attack3");

    AttackConfig jumpSlam;
    jumpSlam.animationName = "Attack3";
    jumpSlam.telegraphDuration = 0.8f;    // 警示 + 前半段抬手
    jumpSlam.windupDuration = 0.4f;       // 后半段抬手到最高点
    jumpSlam.activeDuration = 3.5f;       // 宽松的时间
    int recoveryFrames = 160 - 121 + 1;  // 40 帧
    jumpSlam.recoveryDuration = recoveryFrames / 60.0f;
    jumpSlam.damage = 100;
    jumpSlam.range = 7.0f;
    jumpSlam.angle = 360.0f;
    jumpSlam.warningColor = Vector3(1.0f, 0.3f, 0.0f);
    jumpSlam.warningShape = WarningShape::CIRCLE;
    jumpSlam.canBeParried = false;
    jumpSlam.canBeDodged = true;
    jumpSlam.isCombo = false;

    m_AttackSystem->RegisterAttack("JumpSlam", jumpSlam);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 【阶段2】三连击组合 (拳→踢→重击)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    AttackConfig tripleCombo;
    tripleCombo.animationName = "Punch";  // 第一段动画
    tripleCombo.telegraphDuration = punchDuration * 0.10f;   //  连击更快
    tripleCombo.windupDuration = punchDuration * 0.08f;
    tripleCombo.activeDuration = punchDuration * 0.25f;
    tripleCombo.recoveryDuration = punchDuration * 0.15f;    //  后摇短
    tripleCombo.damage = 35;  // 每段伤害
    tripleCombo.range = 3.5f;
    tripleCombo.angle = 80.0f;
    tripleCombo.warningColor = Vector3(1.0f, 0.3f, 0.8f);  // 紫红色(连击标识)
    tripleCombo.warningShape = WarningShape::CONE;
    tripleCombo.canBeParried = true;
    tripleCombo.canBeDodged = true;
    tripleCombo.parryWindowStart = 0.3f;
    tripleCombo.parryWindowEnd = 0.7f;
    //  连击配置
    tripleCombo.isCombo = true;
    tripleCombo.comboChain = { "Punch", "AttackKick", "Swiping" };  // 拳→踢→重击
    tripleCombo.comboPauseDuration = 0.2f;  // 每段间隔0.2秒
    m_AttackSystem->RegisterAttack("TripleCombo", tripleCombo);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 【阶段3】三连跳 (女武神式)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    AttackConfig tripleJump;
    tripleJump.animationName = "Attack3";
    //缩短每跳的时间，让连击更紧凑
    tripleJump.telegraphDuration = 0.6f;   // 警示时间短
    tripleJump.windupDuration = 0.8f;      // 上升快
    tripleJump.activeDuration = 1.5f;      // 悬停+下落+落地定格
    tripleJump.recoveryDuration = 0.01f;   // 几乎无停顿（除了最后一跳）

    tripleJump.damage = 70;
    tripleJump.range = 6.5f;
    tripleJump.angle = 360.0f;
    tripleJump.warningColor = Vector3(1.0f, 0.0f, 1.0f);
    tripleJump.warningShape = WarningShape::CIRCLE;
    tripleJump.canBeParried = false;
    tripleJump.canBeDodged = true;
    //连击配置
    tripleJump.isCombo = true;
    tripleJump.comboChain = { "TripleJump", "TripleJump", "TripleJump" };
    tripleJump.comboPauseDuration = 0.0f;  // 极短间隔，几乎无缝衔接

    m_AttackSystem->RegisterAttack("TripleJump", tripleJump);
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 【阶段3】四连跳 (地狱难度)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    AttackConfig quadJump;
    quadJump.animationName = "Attack3";

    // 更短的时间，更快的节奏
    quadJump.telegraphDuration = 0.3f;
    quadJump.windupDuration = 0.8f;
    quadJump.activeDuration = 1.2f;
    quadJump.recoveryDuration = 0.01f;

    quadJump.damage = 60;
    quadJump.range = 7.0f;
    quadJump.angle = 360.0f;
    quadJump.warningColor = Vector3(0.8f, 0.0f, 1.0f);
    quadJump.warningShape = WarningShape::CIRCLE;
    quadJump.canBeParried = false;
    quadJump.canBeDodged = true;

    quadJump.isCombo = true;
    quadJump.comboChain = { "QuadJump", "QuadJump", "QuadJump", "QuadJump" };
    quadJump.comboPauseDuration = 0.0f;  // 更短！

    m_AttackSystem->RegisterAttack("QuadJump", quadJump);


}

void Boss::ToggleParryDebugMode() {
    s_ParryDebugMode = !s_ParryDebugMode;
    
    
}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 死亡序列处理
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdateDeathSequence(float deltaTime) {
    m_VictoryTimer += deltaTime;
    bool animationFinished = false;

    // 播放死亡动画
    if (m_AnimationModel) {
        if (m_DeathAnimCurrentFrame < m_DeathAnimFrameCount - 1) {
            m_DeathAnimCurrentFrame++;
            m_AnimationModel->Update("Death", m_DeathAnimCurrentFrame);
        }
        else {
            animationFinished = true;
            int finalFrame = m_DeathAnimFrameCount - 1;
            m_AnimationModel->Update("Death", finalFrame);
        }
    }

    // 身体下沉
    if (animationFinished) {
        float deathAnimDuration = m_AnimationDurations["Death"];
        float sinkTimer = m_VictoryTimer - deathAnimDuration;

        if (sinkTimer > 0.0f) {
            float sinkDuration = 2.0f;
            float sinkProgress = sinkTimer / sinkDuration;

            if (sinkProgress <= 1.0f) {
                m_Position.y = m_DeathStartY - (sinkProgress * sinkProgress * 3.0f);

                float scaleMultiplier = 1.0f - (sinkProgress * sinkProgress);
                m_Scale.x = 0.04f * scaleMultiplier;
                m_Scale.y = 0.04f * scaleMultiplier;
                m_Scale.z = 0.04f * scaleMultiplier;

                if (m_BossHealthBar && !m_BossHealthBar->GetDestroy()) {
                    float alpha = 1.0f - sinkProgress;
                    m_BossHealthBar->SetAlpha(alpha);
                    m_BossDefenceBar->SetAlpha(alpha);
                    if (alpha <= 0.0f) {
                        m_BossHealthBar->Hide();
                        m_BossHealthBar->SetDestroy();
                        m_BossHealthBar = nullptr;
                        m_BossDefenceBar->Hide();
                        m_BossDefenceBar->SetDestroy();
                        m_BossDefenceBar = nullptr;
                    }
                }

                if (m_Shadow) {
                    m_Shadow->SetScale({
                        4.0f * scaleMultiplier,
                        4.0f * scaleMultiplier,
                        4.0f * scaleMultiplier
                        });
                }
            }
        }

        // 完成死亡
        float totalDuration = deathAnimDuration + 2.0f;
        if (m_VictoryTimer >= totalDuration) {
            Manager::SetScene<Result>();
            SetDestroy();
        }
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 破防状态处理
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdateDefenseBreak(float deltaTime) {
    m_DefenseBreakTimer += deltaTime;

    // 播放破防动画
    if (m_AnimationModel) {
        m_Frame++;
        if (m_Frame > 120) m_Frame = 0;
        m_AnimationModel->Update("Idle", m_Frame);
    }

    // 检查破防结束
    if (m_DefenseBreakTimer >= m_DefenseBreakDuration) {
        m_IsDefenseBroken = false;
        m_DefenseBreakTimer = 0.0f;
        m_CurrentDefense = m_MaxDefense;


        if (m_BossDefenceBar && !m_BossDefenceBar->GetDestroy()) {
            m_BossDefenceBar->SetDefense(m_CurrentDefense, m_MaxDefense);
        }

        if (m_ParryIndicator) {
            m_ParryIndicator->Hide();
        }
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 玩家检测
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdatePlayerDetection(PLAYER* player) {
    Vector3 direction = player->GetPosition() - m_Position;
    float distance = direction.length();

    if (distance <= m_AlertRadius) {
        if (!m_HasDetectedPlayer) {
            m_HasDetectedPlayer = true;
       
            if(m_BossBGM && !m_IsBossBGMPlaying) {
                m_BossBGM->Play(true);
                m_IsBossBGMPlaying = true;
			}
        }
        if (m_BossHealthBar && !m_BossHealthBar->IsVisible()) {
            m_BossHealthBar->Show();  // 血条开始增长
        }

        if (m_BossDefenceBar && !m_BossDefenceBar->IsVisible()) {
            m_BossDefenceBar->Show(0.3f);  // 能量条延迟0.3秒后增长
        }
    }
    else {
        if (distance > m_AlertRadius * 5.0f) {  
            if (m_HasDetectedPlayer) {
                m_HasDetectedPlayer = false;

                if (m_BossBGM && m_IsBossBGMPlaying) {
                    m_BossBGM->Play(false); // 停止播放
                    m_IsBossBGMPlaying = false;
				}
            }
            if (m_BossHealthBar) {
                m_BossHealthBar->Hide();
            }
            if (m_BossDefenceBar) {
                m_BossDefenceBar->Hide();
            }
        }
    }
}


// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 移动逻辑
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdateMovement(PLAYER* player, float distance) {
    Vector3 direction = player->GetPosition() - m_Position;
    direction.normalize();

    // 计算朝向
    float targetRotationY = atan2f(direction.x, direction.z) + XM_PI;
    float rotationSpeed = 0.1f;
    float currentY = m_Rotation.y;
    float deltaY = targetRotationY - currentY;

    if (deltaY > XM_PI) deltaY -= 2 * XM_PI;
    if (deltaY < -XM_PI) deltaY += 2 * XM_PI;

    m_Rotation.y = currentY + deltaY * rotationSpeed;

    // 计算移动速度
    float currentSpeed = m_MoveSpeed;
    switch (m_CurrentPhase) {
    case BossPhase::PHASE_2: currentSpeed *= 1.3f; break;
    case BossPhase::PHASE_3: currentSpeed *= 1.5f; break;
    }

    Vector3 aiMovement = direction * currentSpeed;
    Vector3 newPos = m_Position + aiMovement;

    // 检查移动边界
    Terrain* field = Manager::GetScene()->GetGameObject<Terrain>();
    AreaManager* areaManager = AreaManager::GetInstance();

    bool canMove = true;
    if (field) {
        canMove = true;
    }
    if (canMove && areaManager && areaManager->HasActiveArea()) {
        float distanceFromCenter = areaManager->CalculateDistance2D(
            newPos, areaManager->GetCurrentArea()->center);
        canMove = distanceFromCenter <= areaManager->GetCurrentArea()->radius * 1.1f;
    }

    if (canMove) {
        m_Position = newPos;
        SwitchAnimation("ManWalking");
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 攻击逻辑
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdateAttackLogic(PLAYER* player, float distance) {
    // 面向玩家
    Vector3 direction = player->GetPosition() - m_Position;
    direction.normalize();
    float targetRotationY = atan2f(direction.x, direction.z) + XM_PI;
    m_Rotation.y = targetRotationY;

    // 根据阶段选择攻击池
    std::vector<std::string> attackPool;

    switch (m_CurrentPhase) {
    case BossPhase::PHASE_1:
        attackPool = {
            "NormalSlash",
            "GroundSlam",
            "NormalSlash",
            "QuickPunch",
            "FastKick",
            "HeavySwipe",
            "GroundSlam",
            "JumpSlam"
          
        };
        break;

    case BossPhase::PHASE_2:
        attackPool = {
            "NormalSlash",
            "QuickPunch",
            "FastKick",
            "HeavySwipe",
            "GroundSlam",
            "JumpAttack",
            "TripleCombo",
            "TripleCombo",
            "TripleJump"
        };
        break;

    case BossPhase::PHASE_3:
        attackPool = {
            "QuickPunch",
            "FastKick",
            "HeavySwipe",
            "TripleCombo",
            "TripleCombo",
            "TripleJump",
            "TripleJump",
            "QuadJump"
        };
        break;
    }

    // 随机选择攻击
    if (!attackPool.empty()) {
        int randomIndex = rand() % attackPool.size();
        std::string selectedAttack = attackPool[randomIndex];

        if (m_AttackSystem->ExecuteAttack(selectedAttack)) {
            SwitchAnimation("Idle");
        }
    }
}

void Boss::UpdateAnimationState() {
    bool attackAnimPlayed = false;

    BossAttackPattern* currentAttack = m_AttackSystem->GetCurrentAttack();

    if (m_AttackSystem && m_AttackSystem->IsAttacking()) {

        if (currentAttack) {
            bool shouldUpdate = currentAttack->ShouldUpdateBossAnimation();

            if (shouldUpdate) {
                std::string animToPlay = currentAttack->GetCurrentAnimationName();
                int frameToPlay = currentAttack->GetCurrentFrame();


                if (m_AnimationModel) {
                    if (currentAttack->IsJumpAttack()) {
                        Vector3 savedPos = m_Position;
                        m_AnimationModel->SetIgnoreRootMotion(true);
                        m_AnimationModel->Update(animToPlay.c_str(), frameToPlay);
                        m_Position = savedPos;
                        m_AnimationModel->SetIgnoreRootMotion(false);
                    }
                    else {
                        m_AnimationModel->Update(animToPlay.c_str(), frameToPlay);
                    }

                    attackAnimPlayed = true;
                }
                else {
                }
            }
        }
    }

    //  只有在没有播放攻击动画时，才播放移动/待机动画
    if (!attackAnimPlayed) {
        m_Frame++;
        if (m_Frame > 120) m_Frame = 0;

        if (m_IsBlending) {
            float blendRate = m_BlendTimer / m_BlendDuration;
            int prevFrameCount = m_AnimationModel->GetAnimationFrameCount(m_PreviousAnimation.c_str());
            int prevFrame = std::min(m_PreviousFrame, prevFrameCount - 1);

            m_AnimationModel->Update(
                m_PreviousAnimation.c_str(), prevFrame,
                m_CurrentAnimation.c_str(), m_Frame,
                blendRate
            );
        }
        else {
            m_AnimationModel->Update(m_CurrentAnimation.c_str(), m_Frame);
        }
    }

}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// UI和碰撞体更新
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
void Boss::UpdateUIAndColliders() {
    // 更新血条
    if (m_BossHealthBar && !m_BossHealthBar->GetDestroy()) {
        m_BossHealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }
    if (m_BossDefenceBar && !m_BossDefenceBar->GetDestroy()) {
        m_BossDefenceBar->SetDefense(m_CurrentDefense, m_MaxDefense);
    }

    // 更新碰撞体
    if (m_BodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 3.5f;
        m_BodyCollider->SetPosition(colliderPos);
    }

    // 更新Parry调试指示器
    UpdateParryDebug();
}

void Boss::UpdateParryDebug() {
    if (!s_ParryDebugMode) {
        m_IsInParryWindow = false;
        //  调试模式关闭时隐藏
        if (m_ParryIndicator && m_ParryIndicator->IsActive()) {
            m_ParryIndicator->Hide();
        }
        return;
    }
   
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    //  每帧更新感叹号位置
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_ParryIndicator) {
        Vector3 indicatorPos = m_Position;
        indicatorPos.y += 10.0f;  
        m_ParryIndicator->SetPosition(indicatorPos);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检查当前是否在完美反击窗口
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool wasInWindow = m_IsInParryWindow;
    m_IsInParryWindow = false;

    if (m_AttackSystem && m_AttackSystem->IsAttacking()) {
        BossAttackPattern* currentAttack = m_AttackSystem->GetCurrentAttack();
        if (currentAttack && currentAttack->GetPhase() == AttackPhase::ACTIVE) {
            const AttackConfig* config = currentAttack->GetConfig();
            if (config && config->canBeParried) {
                float activeProgress = currentAttack->GetPhaseProgress();

                if (activeProgress >= config->parryWindowStart &&
                    activeProgress <= config->parryWindowEnd) {
                    m_IsInParryWindow = true;

                    if (!wasInWindow) {
                        printf("[Parry Debug]  PARRY WINDOW OPEN!\n");
                    }
                }
            }
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 更新感叹号显示状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_ParryIndicator) {
        if (m_IsInParryWindow) {
            if (!m_ParryIndicator->IsActive()) {
                m_ParryIndicator->Show();
            }
        }
        else {
            if (m_ParryIndicator->IsActive()) {
                m_ParryIndicator->Hide();
            }
        }
    }
}

void Boss::UpdateAI()
{
}