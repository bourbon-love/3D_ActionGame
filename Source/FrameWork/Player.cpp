// ========== player.cpp ==========
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\player.h"
#include "FrameWork\manager.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"
#include "bullet.h"
#include "Enemy\enemy.h"
#include "Scene\scene.h"
#include "FrameWork\explosion.h"
#include "FrameWork\audio.h"
#include "UI\score.h"
#include "Sword\flyingSword.h"
#include "Collision\Collider.h"
#include "Collision\SphereCollider.h"
#include "Combat\AttackSystem.h"
#include "MapFramework\Terrain.h"
#include "MapFramework\AreaManager.h"
#include "Animation\animationModel.h"
#include "TerrainOBJ\ShadowVolume.h"
#include "Combat\PlayerCombatHandler.h"
#include "Combat\SkillSystem.h"
#include "InputBufferSystem.h"
#include "Animation\CombatAnimationManager.h"
#include "Sword\SwordEffectsManager.h"
#include "Animation\AnimationBlendController.h"
#include "COmbat\CameraShake.h"
#include "Combat\HitPause.h"
#include "UI\PlayerHealthBar.h"
#include "UI\PlayerEnergyBar.h"
#include "UI\ItemInventory.h"
#include "UI\ElementDisplay.h"
#include "GameManager.h"
#include "Combat/DefenseSystem.h"

void PLAYER::Init() {
    // === 1. 动画模型初始化 ===
    m_AnimationModel = new AnimationModel();
    m_AnimationModel->Load("asset\\model\\XIA_FBX\\xia.fbx");
    m_AnimationModel->LoadAnimation("asset\\model\\Bot_Idle.fbx", "Idle");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_Running.fbx", "Run");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_RunLeft.fbx", "RunLeft");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_RunRight.fbx", "RunRight");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_RunBack.fbx", "RunBack");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat1.fbx", "combat1");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat2.fbx", "combat2");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat3.fbx", "combat3");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat4.fbx", "combat4");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat5.fbx", "combat5");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\xia_combat6.fbx", "combat6");
    m_AnimationModel->LoadAnimation("asset\\model\\XIA_FBX\\Dying.fbx", "Dying");

    m_AnimationName = "Idle";
    m_AnimationNameNext = "Idle";
    m_AnimationBlend = 0.0f;
    m_Frame = 0;

    m_Scale = { 0.02f, 0.02f, 0.02f };


    m_MaxHealth = 200;
    m_CurrentHealth = m_MaxHealth;
    m_MaxEnergy = 100.0f;
    m_CurrentEnergy = m_MaxEnergy;

    // === 2. 着色器加载 ===
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

    // === 3. 音效 ===
    m_SE = new Audio();
    m_SE->Load("asset\\audio\\gun.wav");


    // === 5. 移动参数 ===
    m_MoveSpeed = 0.12f;
    m_RunSpeedMultiplier = 1.8f;
    m_MouseControlEnabled = true;
    m_RotationSpeed = 0.15f;
    m_IsMoving = false;
    m_LastMoveDirection = Vector3(0.0f, 0.0f, 0.0f);
    // === 6. Dash系统 ===
    m_DashDistance = 5.0f;     
    m_DashSpeed = 15.0f;       
    m_MaxDashTime = 0.25f;   
    m_DashCooldown = 0.8f;    
    m_CurrentDashCooldown = 0.0f;
    m_IsDashing = false;
    m_DashStartPosition = Vector3::Zero();
    m_LastWPressTime = -999.0f;
    m_LastAPressTime = -999.0f;
    m_LastSPressTime = -999.0f;
    m_LastDPressTime = -999.0f;
    m_DoubleClickWindow = 0.3f;

    // === 7. 阴影 ===
    m_Shadow = new ShadowVolume();
    m_Shadow->Init();

    // === 8. 五行系统 ===
    m_CurrentWuXingElement = WuXingElement::METAL;

    // === 9. 地形平滑移动 ===
    m_TargetHeight = 0.0f;
    m_HeightSmoothSpeed = 10.0f;
    m_EnableHeightSmoothing = true;
    m_HeightDeadZone = 0.25f;
    m_StableHeight = m_Position.y;
    m_UseHeightDeadZone = true;
    m_FixedHeight = 4.0f;        
    m_UseFixedHeight = true;     

    m_IsKnockedBack = false;
    m_KnockbackVelocity = Vector3::Zero();
    m_KnockbackTimer = 0.0f;
    m_KnockbackDuration = 0.2f;     // 击退持续时间
    m_KnockbackDecay = 8.0f;        // 衰减速度（越大衰减越快）
    m_KnockbackCooldown = 0.5f;     // 击退冷却时间
    m_KnockbackCooldownTimer = 0.0f;

    //死亡系统初始化
    m_IsDying = false;
    m_DeathTimer = 0.0f;
    m_DeathAnimDuration = 0.0f;
    m_DeathAnimCurrentFrame = 0;
    m_DeathAnimFrameCount = 0;
    m_RespawnTriggered = false;

    if (m_AnimationModel) {
        m_DeathAnimFrameCount = m_AnimationModel->GetAnimationFrameCount("Dying");
        m_DeathAnimDuration = m_AnimationModel->GetAnimationDuration("Dying");
    }

    // === 10. 创建战斗系统组件 ===
    AttackSystem* attackSystem = Manager::GetScene()->AddGameObject<AttackSystem>(0);

    FlyingSword* flyingSword = Manager::GetScene()->AddGameObject<FlyingSword>(1);
    flyingSword->SetScale({ 0.3f, 0.3f, 0.3f });
    flyingSword->SetPlayerTransform(m_Position, m_Rotation);

    if (attackSystem) {
        flyingSword->SetAttackSystem(attackSystem);
    }

    InputBufferSystem* inputBuffer = new InputBufferSystem();

    SkillSystem* skillSystem = new SkillSystem(this, flyingSword);
    skillSystem->Initialize();

    CombatAnimationManager* combatAnimManager = new CombatAnimationManager(this, nullptr);
    combatAnimManager->Initialize();
    combatAnimManager->SetPlayerAnimationModel(m_AnimationModel);

    m_BlendController = new AnimationBlendController(this);

    inputBuffer->SetExecuteCallback([flyingSword, combatAnimManager, attackSystem]() {
        if (flyingSword && !flyingSword->GetDestroy()) {
            printf(" InputBuffer executing attack\n");

            // 1. 触发飞剑攻击
            flyingSword->TriggerAttack();

            // 2. 启动战斗动画
            if (combatAnimManager && attackSystem) {
                int comboIndex = combatAnimManager->GetCurrentComboIndex();
                printf(" Starting combat animation %d\n", comboIndex);
                combatAnimManager->StartCombatAnimation(comboIndex);
            }
        }
    });

    inputBuffer->SetCanAttackCallback([flyingSword]() -> bool {
        if (!flyingSword || flyingSword->GetDestroy()) {
            return false;
        }
        return flyingSword->CanAttack();
    });

    // === 11. 创建战斗处理器 ===
    m_CombatHandler = new PlayerCombatHandler(this);
    m_CombatHandler->Initialize(flyingSword, skillSystem, inputBuffer,
        combatAnimManager, attackSystem);
    
    // 创建防御系统 
    // === 12. 设置回调 ===
    combatAnimManager->SetOnAnimationStart([inputBuffer](int combo, float duration) {
        if (inputBuffer) {
            printf(" Animation %d started, notifying InputBuffer (%.2fs)\n", combo, duration);
            inputBuffer->StartAttack(duration);
        }
        });

    combatAnimManager->SetOnAnimationEnd([inputBuffer](int combo) {
        if (inputBuffer) {
            printf(" Animation %d ended, notifying InputBuffer\n", combo);
            inputBuffer->EndAttack();
        }
        });

    // === 13. 设置玩家碰撞体 ===
    SetupPlayerCollider();

    // === 14. 地形初始位置 ===
    Vector3 pos = GetPosition();
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    if (terrain) {
        m_TargetHeight = terrain->GetHeightAt(pos.x, pos.z) + 1.0f;
        pos.y = m_TargetHeight;
        SetPosition(pos);
    }
    m_BlendController->Initialize(m_AnimationModel, m_CombatHandler);


    m_HealthBar = Manager::GetScene()->AddGameObject<PlayerHealthBar>(4);
    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    m_EnergyBar = Manager::GetScene()->AddGameObject<PlayerEnergyBar>(4);
    if (m_EnergyBar) {
        m_EnergyBar->SetEnergy(m_CurrentEnergy, m_MaxEnergy);
    }

    m_ItemInventory = Manager::GetScene()->AddGameObject<ItemInventory>(4);
    m_ElementDisplay = Manager::GetScene()->AddGameObject<ElementDisplay>(4);
    if (m_ElementDisplay) {
        m_ElementDisplay->SetActiveElement(ElementType::METAL);
    }
}

void PLAYER::Draw() {
    m_Shadow->Draw();

    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    {
        XMMATRIX world, scale, rot, trans;
        scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
        rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
        trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
        world = scale * rot * trans;

        Renderer::SetWorldMatrix(world);
        m_AnimationModel->Draw();
    }

    /*ImGui::Begin("Player");
    
	ImGui::InputFloat3("Position", (float*)&m_Position);
    
    ImGui::End();*/
}


void PLAYER::Update() {
    float deltaTime = Manager::GetDeltaTime();

    Scene* scene = Manager::GetScene();
    Camera* camera = scene->GetGameObject<Camera>();

  // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
  // 0. 死亡状态处理 (最优先)
  // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsDying) {
        UpdateDeath(deltaTime);
        return;  
    }

    if (m_CurrentHealth <= 0 && !m_IsDying) {
        TriggerDeath();
        return;
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 调试输入
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('K')) {
        PrintDetailedPosition();
    }
    if (Input::GetKeyTrigger(VK_F1)) {
        bool currentState = Collider::IsDebugEnabled();
        Collider::SetDebugDraw(!currentState);
    }

    HandleWuXingInput();  // E键切换五行
    HandleItemInput();    // Q键切换葫芦

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 更新冷却计时器
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_KnockbackCooldownTimer > 0.0f) {
        m_KnockbackCooldownTimer -= deltaTime;
    }
    if (m_CurrentDashCooldown > 0) {
        m_CurrentDashCooldown -= deltaTime;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 4. 飞剑位置同步
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    FlyingSword* flyingSword = GetFlyingSword();
    if (flyingSword && !flyingSword->GetDestroy()) {
        flyingSword->SetPlayerTransform(m_Position, m_Rotation);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 5. 战斗系统更新（优先）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CombatHandler) {
        m_CombatHandler->Update(deltaTime);
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 6. 鼠标控制旋转（始终启用）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_MouseControlEnabled) {
        HandleMouseControl();
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 7. 固定高度
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_UseFixedHeight) {
        m_Position.y = m_FixedHeight;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 8. 双击Dash检测（在移动状态机之前！）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool isAttacking = m_CombatHandler && m_CombatHandler->IsAttacking();

    if (camera && CanDash() && !isAttacking && !m_IsDashing && !m_IsKnockedBack) {
        HandleDoubleClickDash(camera);
    }


    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    //  9. 移动状态机（检查顺序：击退 > Dash > 移动）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsKnockedBack) {
        printf("   State: Knockback\n");
        UpdateKnockback();
    }
    else if (m_IsDashing) {
        printf("   State: Dashing \n");
        UpdateDash();
    }
    else {
        // printf("   State: Normal movement\n");
        HandleMovementInput();
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 10. 动画更新
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    bool isPlayingSkill = m_CombatHandler && m_CombatHandler->IsPlayingSkill();
    bool isCombatAnimActive = m_CombatHandler && m_CombatHandler->GetAnimationProgress() < 1.0f;
    bool isInCombat = isPlayingSkill || isCombatAnimActive;

    if (isInCombat && m_BlendController->IsCombatMovementEnabled() && m_IsMoving) {
        float attackProgress = m_CombatHandler->GetAnimationProgress();
        m_BlendController->UpdateCombatMoveBlend(m_LastMoveDirection, attackProgress);
        m_BlendController->Update(deltaTime);
    }
    else if (isInCombat) {
        m_BlendController->StopBlending();
        UpdateCombatAnimation();
    }
    else {
        m_BlendController->StopBlending();
        UpdateMovementAnimation();
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 11. 战斗输入处理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CombatHandler) {
        m_CombatHandler->HandleCombatInput();
        //m_CombatHandler->ProcessShootAttack();
    }
    //HandleMouseCombat();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 12. 能量恢复
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CurrentEnergy < m_MaxEnergy) {
        // ⭐⭐⭐ 获取防御状态 ⭐⭐⭐
        bool isDefending = false;
        bool isAttacking = false;

        if (m_CombatHandler) {
            DefenseSystem* defenseSystem = m_CombatHandler->GetDefenseSystem();
            if (defenseSystem) {
                isDefending = defenseSystem->IsDefending();
            }
            isAttacking = m_CombatHandler->IsAttacking();
        }

        // ⭐⭐⭐ 只在非防御状态恢复精力 ⭐⭐⭐
        if (!isDefending) {
            float regenRate = ENERGY_REGEN_RATE;  // 默认3.0/秒

            // 攻击时减速恢复
            if (isAttacking) {
                regenRate *= 0.3f;  // 攻击时只恢复30%速度
            }

            m_CurrentEnergy += regenRate * deltaTime;
            if (m_CurrentEnergy > m_MaxEnergy) {
                m_CurrentEnergy = m_MaxEnergy;
            }

            // ⭐ 调试:每60帧打印一次
            static int regenDebugCounter = 0;
            if (++regenDebugCounter % 60 == 0) {
                printf("[Player] Energy regen: %.2f (+%.2f/s)\n",
                    m_CurrentEnergy, regenRate);
            }
        }
        
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 13. 五行系统输入
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    HandleWuXingInput();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 15. UI更新
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    UpdateUI();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 16. 碰撞体和阴影位置更新
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_PlayerBodyCollider) {
        Vector3 colliderPos = m_Position;
        colliderPos.y += 2.0f;
        m_PlayerBodyCollider->SetPosition(colliderPos);
    }
    m_Shadow->SetPosition(m_Position - Vector3(0.0f, 2.0f, 0.0f));
}
void PLAYER::Release() {
    printf(" Player::Release() - Start cleanup\n");

    // === 1. 清理战斗处理器(会自动清理所有战斗组件) ===
    if (m_CombatHandler) {
        delete m_CombatHandler;
        m_CombatHandler = nullptr;
    }

    // === 2. 清理玩家碰撞体 ===
    if (m_PlayerBodyCollider) {
        m_PlayerBodyCollider->SetOnTriggerEnter(nullptr);
        m_PlayerBodyCollider->SetParentObject(nullptr);
        m_PlayerBodyCollider->SetDestroy();
        m_PlayerBodyCollider = nullptr;
    }

    // === 3. 清理音效 ===
    if (m_SE) {
        m_SE->Uninit();
        delete m_SE;
        m_SE = nullptr;
    }

    // === 4. 清理阴影 ===
    if (m_Shadow) {
        m_Shadow->Release();
        delete m_Shadow;
        m_Shadow = nullptr;
    }

    // === 5. 清理动画模型 ===
    if (m_BlendController) {
        delete m_BlendController;
        m_BlendController = nullptr;
    }
    if (m_AnimationModel) {
        m_AnimationModel->Uninit();
        delete m_AnimationModel;
        m_AnimationModel = nullptr;
    }

    // === 6. 清理DirectX资源 ===
    if (m_InputLayout) {
        m_InputLayout->Release();
        m_InputLayout = nullptr;
    }
    if (m_VertexShader) {
        m_VertexShader->Release();
        m_VertexShader = nullptr;
    }
    if (m_PixelShader) {
        m_PixelShader->Release();
        m_PixelShader = nullptr;
    }

    printf(" Player::Release() - Cleanup complete\n");
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 生命系统
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PLAYER::TakeDamage(int damage) {
    if (m_IsDying) {
        return;
    }

    //通过CombatHandler访问DefenseSystem
    if (m_CombatHandler) {
        DefenseSystem* defenseSystem = m_CombatHandler->GetDefenseSystem();

        if (defenseSystem && defenseSystem->IsDefending()) {
            DefenseResult result = defenseSystem->OnAttackReceived(damage);

            switch (result) {
            case DefenseResult::Perfect:
                printf("[Player]Perfect block! No damage taken\n");
                return;

            case DefenseResult::Normal:
                // 普通防御已经在DefenseSystem中处理了伤害
                return;

            case DefenseResult::Broken:
                // 防御被破,正常扣血
                break;

            default:
                break;
            }
        }
    }

    // 正常受伤逻辑
    m_CurrentHealth -= damage;

    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    printf("[Player] took %d damage, health: %d/%d\n", damage, m_CurrentHealth, m_MaxHealth);

    if (m_CurrentHealth <= 0) {
        TriggerDeath();
    }
}

void PLAYER::Heal(int amount) {
    m_CurrentHealth += amount;
    if (m_CurrentHealth > m_MaxHealth) {
        m_CurrentHealth = m_MaxHealth;
    }

    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    printf(" Player healed %d, health: %d/%d\n", amount, m_CurrentHealth, m_MaxHealth);
}


void PLAYER::StartDash(Vector3 direction) {
    if (!HasEnergy(ENERGY_COST_DASH)) {
        return;
    }

    if (!ConsumeEnergy(ENERGY_COST_DASH)) {
        return;
    }

    m_IsDashing = true;
    m_DashDirection = direction;
    m_DashDirection.normalize();
    m_DashTime = 0.0f;
    m_CurrentDashCooldown = m_DashCooldown;
    m_DashStartPosition = m_Position;
}

void PLAYER::UpdateDash() {

    float deltaTime = Manager::GetDeltaTime();
    m_DashTime += deltaTime;

    Vector3 traveledVec = m_Position - m_DashStartPosition;
    traveledVec.y = 0.0f;
    float distanceTraveled = traveledVec.length();


    if (distanceTraveled >= m_DashDistance || m_DashTime >= m_MaxDashTime) {
        m_IsDashing = false;
        m_DashTime = 0.0f;
        return;
    }

    float remainingDistance = m_DashDistance - distanceTraveled;
    float frameDistance = (m_DashDistance / m_MaxDashTime) * deltaTime;

    if (frameDistance > remainingDistance) {
        frameDistance = remainingDistance;
    }

    Vector3 dashMovement = m_DashDirection * frameDistance;
    Vector3 newPos = m_Position + dashMovement;


    if (CanMoveTo(newPos)) {
        m_Position.x = newPos.x;
        m_Position.z = newPos.z;

        if (m_UseFixedHeight) {
            m_Position.y = m_FixedHeight;
        }
    }
    else {
        m_IsDashing = false;
        m_DashTime = 0.0f;
    }
}

bool PLAYER::CanDash() const {
    return !m_IsDashing && m_CurrentDashCooldown <= 0.0f;
}

void PLAYER::HandleDashInput() {

    if (!HasEnergy(ENERGY_COST_DASH)) {
        return;
    }
    Vector3 dashDir(0.0f, 0.0f, 0.0f);

    if (m_MouseControlEnabled) {
        Vector3 mouseWorldPos = Input::GetMouseWorldPosition();
        dashDir = mouseWorldPos - m_Position;
        dashDir.y = 0.0f;

        if (dashDir.length() < 0.1f) {
            dashDir = GetForward();
        }
    }
    else {
        Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
        if (!camera) return;

        if (Input::GetKeyPress('W')) dashDir += camera->GetForward();
        if (Input::GetKeyPress('S')) dashDir -= camera->GetForward();
        if (Input::GetKeyPress('A')) dashDir -= camera->GetRight();
        if (Input::GetKeyPress('D')) dashDir += camera->GetRight();

        if (dashDir.length() == 0) {
            dashDir = GetForward();
        }
    }

    StartDash(dashDir);
}

void PLAYER::HandleDoubleClickDash(Camera* camera) {
    static float totalTime = 0.0f;
    totalTime += Manager::GetRealDeltaTime();

    Vector3 cameraForward = camera->GetHorizontalForward();
    Vector3 cameraRight = camera->GetHorizontalRight();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检测双击W - 向前Dash
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('W')) {
        if (totalTime - m_LastWPressTime < m_DoubleClickWindow) {
            printf(" Double-tap W detected! Dashing forward\n");
            StartDash(cameraForward);
        }
        m_LastWPressTime = totalTime;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检测双击A - 向左Dash
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('A')) {
        if (totalTime - m_LastAPressTime < m_DoubleClickWindow) {
            Vector3 leftDir = cameraRight * -1.0f;
            StartDash(leftDir);
        }
        m_LastAPressTime = totalTime;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检测双击S - 向后Dash
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('S')) {
        if (totalTime - m_LastSPressTime < m_DoubleClickWindow) {
            printf(" Double-tap S detected! Dashing backward\n");
            Vector3 backwardDir = cameraForward * -1.0f;
            StartDash(backwardDir);
        }
        m_LastSPressTime = totalTime;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 检测双击D - 向右Dash
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('D')) {
        if (totalTime - m_LastDPressTime < m_DoubleClickWindow) {
            printf(" Double-tap D detected! Dashing right\n");
            StartDash(cameraRight);
        }
        m_LastDPressTime = totalTime;
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Space キー - 移動方向へ Dash
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger(VK_SPACE)) {
        Vector3 spaceDir(0.0f, 0.0f, 0.0f);
        if (Input::GetKeyPress('W')) spaceDir += cameraForward;
        if (Input::GetKeyPress('S')) spaceDir -= cameraForward;
        if (Input::GetKeyPress('A')) spaceDir -= cameraRight;
        if (Input::GetKeyPress('D')) spaceDir += cameraRight;
        if (spaceDir.length() < 0.1f) spaceDir = cameraForward;
        StartDash(spaceDir);
    }
}
void PLAYER::HandleMovementInput() {
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    if (!camera) return;
    if (Input::GetKeyTrigger('H')) {
        Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
        if (terrain) {

            // 采样3x3网格
            for (int z = -1; z <= 1; z++) {
                for (int x = -1; x <= 1; x++) {
                    float sampleX = m_Position.x + x * 0.5f;
                    float sampleZ = m_Position.z + z * 0.5f;
                    float height = terrain->GetHeightAt(sampleX, sampleZ);

                }
            }
        }
    }
    m_Frame++;

    Vector3 moveDirection(0.0f, 0.0f, 0.0f);
    bool isMoving = false;
    Vector3 inputDirection(0.0f, 0.0f, 0.0f);

    Vector3 cameraForward = camera->GetHorizontalForward();
    Vector3 cameraRight = camera->GetHorizontalRight();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 收集输入
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyPress('W')) {
        inputDirection += cameraForward;
        isMoving = true;
    }
    if (Input::GetKeyPress('S')) {
        inputDirection -= cameraForward;
        isMoving = true;
    }
    if (Input::GetKeyPress('A')) {
        inputDirection -= cameraRight;
        isMoving = true;
    }
    if (Input::GetKeyPress('D')) {
        inputDirection += cameraRight;
        isMoving = true;
    }

    if (!isMoving) {
        m_IsMoving = false;
        m_LastMoveDirection = Vector3::Zero();
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 2. 计算移动速度
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    moveDirection = inputDirection.normalize();

    float currentSpeed = m_MoveSpeed;
    bool isInCombat = m_CombatHandler && m_CombatHandler->IsAttacking();

    if (isInCombat && m_BlendController && m_BlendController->IsCombatMovementEnabled()) {
        currentSpeed *= m_BlendController->GetCombatMoveSpeedMultiplier();
    }
    else if (Input::GetKeyPress(VK_LSHIFT)) {
        currentSpeed *= m_RunSpeedMultiplier;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 智能移动系统
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Vector3 movement = moveDirection * currentSpeed;
    Vector3 targetPosition = m_Position + movement;

    //  方案A: 直接移动
    if (CanMoveToTerrain(targetPosition)) {
        m_Position.x = targetPosition.x;
        m_Position.z = targetPosition.z;
    }
    //  方案B: 尝试智能爬坡
    else {
        Vector3 climbedPos;
        if (TrySmoothClimb(m_Position, targetPosition, climbedPos)) {
            m_Position.x = climbedPos.x;
            m_Position.z = climbedPos.z;
        }
        //  方案C: 智能滑动
        else {
            Vector3 slideDir = FindBestSlideDirection(movement);
            if (slideDir.length() > 0.01f) {
                Vector3 slideTarget = m_Position + slideDir;
                if (CanMoveToTerrain(slideTarget)) {
                    m_Position.x = slideTarget.x;
                    m_Position.z = slideTarget.z;
                }
            }
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 4. 固定高度
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_UseFixedHeight) {
        m_Position.y = m_FixedHeight;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 5. 保存状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_IsMoving = isMoving;
    m_LastMoveDirection = moveDirection;
}

std::string PLAYER::CalculateMovementAnimation(const Vector3& moveDirection) {
    Vector3 playerForward;
    playerForward.x = sinf(m_Rotation.y);
    playerForward.y = 0.0f;
    playerForward.z = cosf(m_Rotation.y);
    playerForward.normalize();

    Vector3 playerRight;
    playerRight.x = cosf(m_Rotation.y);
    playerRight.y = 0.0f;
    playerRight.z = -sinf(m_Rotation.y);
    playerRight.normalize();

    float forwardDot = moveDirection * playerForward;
    float rightDot = moveDirection * playerRight;

    float threshold = 0.5f;

    if (fabs(forwardDot) > fabs(rightDot)) {
        if (forwardDot > threshold) {
            return "Run";
        }
        else if (forwardDot < -threshold) {
            return "RunBack";
        }
    }

    if (fabs(rightDot) > threshold) {
        if (rightDot > 0) {
            return "RunRight";
        }
        else {
            return "RunLeft";
        }
    }

    if (forwardDot > 0) return "Run";
    else if (forwardDot < 0) return "RunBack";
    else if (rightDot > 0) return "RunRight";
    else return "RunLeft";
}

void PLAYER::HandleMouseControl() {
    Vector3 mouseWorldPos = Input::GetMouseWorldPosition();
    Vector3 directionToMouse = mouseWorldPos - m_Position;
    directionToMouse.y = 0.0f;

    if (directionToMouse.length() > 0.1f) {
        directionToMouse.normalize();
        float targetRotationY = atan2f(directionToMouse.x, directionToMouse.z);
        SmoothRotateToTarget(targetRotationY);
    }
}

void PLAYER::SmoothRotateToTarget(float targetRotationY) {
    float currentY = m_Rotation.y;
    float deltaY = targetRotationY - currentY;

    if (deltaY > XM_PI) deltaY -= 2 * XM_PI;
    if (deltaY < -XM_PI) deltaY += 2 * XM_PI;

    m_Rotation.y = currentY + deltaY * m_RotationSpeed;
}


void PLAYER::HandleMouseCombat() {
    if (Input::GetMouseTrigger(1)) {  
        if (!HasEnergy(ENERGY_COST_SHOOT)) {
            return;
        }

        if (ConsumeEnergy(ENERGY_COST_SHOOT)) {
            FireBulletTowardsMouse(BulletType::Normal);
        }
    }
}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 碰撞和环境
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

bool PLAYER::CanMoveTo(const Vector3& position) {
   /* AreaManager* areaManager = AreaManager::GetInstance();

    if (areaManager && areaManager->IsPositionBlockedByCrossWalls(position)) {
        return false;
    }

    if (areaManager && !areaManager->IsPositionInActiveQuadrant(position)) {
        return false;
    }

    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    if (terrain) {
        float terrainRadius = terrain->GetTerrainRadius();
        Vector3 center = terrain->GetTerrainWorldCenter();

        float distance = sqrtf(
            (position.x - center.x) * (position.x - center.x) +
            (position.z - center.z) * (position.z - center.z)
        );

        if (distance > terrainRadius * 0.95f) {
            return false;
        }
    }*/

    return true;
}

void PLAYER::TrySlideMovement(const Vector3& attemptedMovement) {
    Vector3 xMovement(attemptedMovement.x, 0.0f, 0.0f);
    Vector3 newPosX = m_Position + xMovement;
    if (CanMoveTo(newPosX)) {
        m_Position = newPosX;
        return;
    }

    Vector3 zMovement(0.0f, 0.0f, attemptedMovement.z);
    Vector3 newPosZ = m_Position + zMovement;
    if (CanMoveTo(newPosZ)) {
        m_Position = newPosZ;
        return;
    }

    Vector3 reducedMovement = attemptedMovement * 0.5f;
    Vector3 newPosReduced = m_Position + reducedMovement;
    if (CanMoveTo(newPosReduced)) {
        m_Position = newPosReduced;
    }
}


void PLAYER::SetupPlayerCollider() {

    m_PlayerBodyCollider = Manager::GetScene()->AddGameObject<SphereCollider>(1);
    if (m_PlayerBodyCollider) {
        m_PlayerBodyCollider->SetCategory(ColliderCategory::PLAYER);
        m_PlayerBodyCollider->SetRadius(0.8f);

        Vector3 colliderPos = m_Position;
        colliderPos.y = 3.5f;
        m_PlayerBodyCollider->SetPosition(colliderPos);


        m_PlayerBodyCollider->SetTrigger(true);
        m_PlayerBodyCollider->SetParentObject(this);

        m_PlayerBodyCollider->AddCollisionCategory(ColliderCategory::PICKUP);
        m_PlayerBodyCollider->AddCollisionCategory(ColliderCategory::PHYSICS);

        m_PlayerBodyCollider->SetOnTriggerEnter([this](const CollisionData& data) {
            if (data.category == ColliderCategory::PICKUP) {
                HandlePickup(data.other);
            }
           
            else if (data.category == ColliderCategory::PHYSICS) {
                Collider* otherCollider = dynamic_cast<Collider*>(data.other);
                if (otherCollider && otherCollider->GetParentObject()) {
                    Enemy* enemy = dynamic_cast<Enemy*>(otherCollider->GetParentObject());
                    if (enemy) {
                        Vector3 knockbackDir = m_Position - enemy->GetPosition();
                        knockbackDir.y = 0.0f;

                        if (knockbackDir.length() > 0.1f) {
                            if (knockbackDir.length() > 0.1f) {
                                float knockbackForce = 10.0f;  
                                ApplyKnockback(knockbackDir, knockbackForce);
                            }
                        }
                    }
                }
            }
            });

        printf(" Player body collider setup complete\n");
    }

}

void PLAYER::HandlePickup(Collider* pickupCollider) {
    pickupCollider->SetDestroy();
}


void PLAYER::CheckEnvironmentalHazards() {
    AreaManager* areaManager = AreaManager::GetInstance();
    if (!areaManager || !areaManager->HasActiveArea()) {
        return;
    }
}

void PLAYER::UpdateUI() {

    

    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }

    if (m_EnergyBar) {
        m_EnergyBar->SetEnergy(m_CurrentEnergy, m_MaxEnergy);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 五行系统
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void PLAYER::HandleWuXingInput() {
    if (Input::GetKeyTrigger('E')) {
        if (m_ElementDisplay) {
            int current = static_cast<int>(m_ElementDisplay->GetActiveElement());
            int next = (current + 1) % 5;  // 顺时针：0→1→2→3→4→0
            ElementType nextElement = static_cast<ElementType>(next);

            m_ElementDisplay->SetActiveElement(nextElement);

            // 同步到飞剑的五行效果
            SetWuXingElement(static_cast<WuXingElement>(next));

        }
    }
}

void PLAYER::SetWuXingElement(WuXingElement element) {
    if (m_CurrentWuXingElement == element) return;
    m_CurrentWuXingElement = element;

    FlyingSword* flyingSword = GetFlyingSword();
    if (flyingSword && !flyingSword->GetDestroy()) {
        SwordEffectsManager* effectsManager = flyingSword->GetEffectsManager();
        if (effectsManager) {
            effectsManager->SetWuXingElement(element);
            effectsManager->SetWuXingActive(true);
        }
    }
    printf(" WuXing element changed\n");
}



void PLAYER::TriggerWuXingBurst() {
    FlyingSword* flyingSword = GetFlyingSword();
    if (flyingSword && !flyingSword->GetDestroy()) {
        SwordEffectsManager* effectsManager = flyingSword->GetEffectsManager();
        if (effectsManager && effectsManager->IsWuXingActive()) {
            effectsManager->TriggerWuXingBurst();
            printf(" WuXing burst triggered!\n");
        }
    }
}


void PLAYER::FireBulletTowardsMouse(BulletType bulletType) {
    Vector3 shootDirection = GetForward();

    if (shootDirection.length() > 0.1f) {
        shootDirection.normalize();
        Bullet* sword = Manager::GetScene()->AddGameObject<Bullet>(1);

        Vector3 launchPos = m_Position;
        launchPos.y += 1.0f;
        sword->LaunchSword(launchPos, shootDirection, 55.0f);
    }
}

void PLAYER::FireHomingBullet() {
    Enemy* nearestEnemy = FindNearestEnemy();

    if (nearestEnemy) {
        Bullet* bullet = Manager::GetScene()->AddGameObject<Bullet>(1);
        bullet->SetPosition(Vector3(m_Position.x, m_Position.y + 1.0f, m_Position.z));
        bullet->SetVolocity(GetForward() * 0.6f);
        bullet->Shot(Vector3(m_Position.x, m_Position.y + 1.0f, m_Position.z), nearestEnemy->GetPosition());
    }
    else {
        FireBulletTowardsMouse(BulletType::Normal);
    }
}

Enemy* PLAYER::FindNearestEnemy() {
    auto enemies = Manager::GetScene()->GetGameObjects<Enemy>();
    if (enemies.empty()) return nullptr;

    Enemy* nearestEnemy = nullptr;
    float minDistance = FLT_MAX;

    for (auto enemy : enemies) {
        float distance = (enemy->GetPosition() - m_Position).length();
        if (distance < minDistance) {
            minDistance = distance;
            nearestEnemy = enemy;
        }
    }

    return nearestEnemy;
}

void PLAYER::ToggleMouseControl() {
    m_MouseControlEnabled = !m_MouseControlEnabled;
    printf(" Mouse control: %s\n", m_MouseControlEnabled ? "ON" : "OFF");
}

// === 战斗状态查询(转发给CombatHandler) ===
bool PLAYER::IsAnyWeaponAttacking() const {
    return m_CombatHandler ? m_CombatHandler->IsAnyWeaponAttacking() : false;
}

float PLAYER::GetAttackProgress() const {
    return m_CombatHandler ? m_CombatHandler->GetAttackProgress() : 1.0f;
}

void PLAYER::NotifyWeaponAttackStart(float duration, const std::string& weaponType) {
    if (m_CombatHandler) {
        m_CombatHandler->NotifyWeaponAttackStart(duration, weaponType);
    }
}

void PLAYER::NotifyWeaponAttackEnd() {
    if (m_CombatHandler) {
        m_CombatHandler->NotifyWeaponAttackEnd();
    }
}

void PLAYER::TriggerHitEffects(Vector3 hitPosition, const std::string& attackName) {
    if (m_CombatHandler) {
        m_CombatHandler->TriggerHitEffects(hitPosition, attackName);
    }
}

FlyingSword* PLAYER::GetFlyingSword() const {
    if (m_CombatHandler) {
        return m_CombatHandler->GetFlyingSword();
    }
    return nullptr;
}

bool PLAYER::HasValidWeapons() const {
    FlyingSword* sword = GetFlyingSword();
    return sword && !sword->GetDestroy();
}

void PLAYER::UpdateMovementAnimation() {
    if (!m_AnimationModel) {
        printf(" AnimationModel is null!\n");
        return;
    }

  

    if (m_IsMoving) {
        std::string animName = CalculateMovementAnimation(m_LastMoveDirection);
        m_AnimationModel->Update(animName.c_str(), m_Frame);
    }
    else {
        m_AnimationModel->Update("Idle", m_Frame);
    }
}

Vector3 PLAYER::GetForward() const {
    Vector3 forward;
    forward.x = sinf(m_Rotation.y);
    forward.y = 0.0f;
    forward.z = cosf(m_Rotation.y);
    return forward.normalize();
}

Vector3 PLAYER::GetRight() const {
    Vector3 right;
    right.x = cosf(m_Rotation.y);
    right.y = 0.0f;
    right.z = -sinf(m_Rotation.y);
    return right.normalize();
}


void PLAYER::UpdateCombatAnimation() {
    if (!m_AnimationModel || !m_CombatHandler) {
        return;
    }

    if (m_CombatHandler->IsPlayingSkill()) {
        if (!m_AnimationModel || !m_CombatHandler) {
            return;
        }

        // === 技能动画 ===
        if (m_CombatHandler->IsPlayingSkill()) {
            std::string skillAnim = m_CombatHandler->GetCurrentCombatAnimation();

            float skillProgress = m_CombatHandler->GetAnimationProgress();
            int totalFrames = 250;  // combat6 的总帧数
            int currentFrame = (int)(skillProgress * totalFrames);
            currentFrame = std::max(0, std::min(currentFrame, totalFrames - 1));

            static int debugCounter = 0;
            if (++debugCounter % 30 == 0) {
                printf(" Skill: %s, progress: %.1f%%, frame: %d/%d\n",
                    skillAnim.c_str(), skillProgress * 100, currentFrame, totalFrames);
            }

            m_AnimationModel->Update(skillAnim.c_str(), currentFrame);
            return;
        }

    }
}

void PLAYER::HandleItemInput()
{
    if (!m_ItemInventory) return;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Q键：切换到上一个葫芦（逆时针）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('Q')) {
        int current = m_ItemInventory->GetSelectedSlot();
        int prev = (current - 1 + 4) % 4;  // 逆时针：0→3→2→1→0

        m_ItemInventory->SelectSlot(prev);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // R键：使用当前选中的葫芦
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (Input::GetKeyTrigger('R')) {
        UseSelectedItem();
    }
}

void PLAYER::UseSelectedItem() {
    if (!m_ItemInventory) return;

    int selectedSlot = m_ItemInventory->GetSelectedSlot();

    if (m_ItemInventory->GetSlotCount(selectedSlot) <= 0) {
        return;
    }

    bool effectApplied = false;

    switch (selectedSlot) {
    case 0:  // 红色葫芦 - 恢复生命
        if (m_CurrentHealth < m_MaxHealth) {
            Heal(30);
            effectApplied = true;
        }
        break;

    case 1:  // 蓝色葫芦 - 恢复能量
        if (m_CurrentEnergy < m_MaxEnergy) {
            RestoreEnergy(50.0f);
            effectApplied = true;
        }
        break;

    case 2:  // 绿色葫芦 - 解毒/护盾
        effectApplied = true;
        break;

    case 3:  // 黄色葫芦 - 攻击增益
        effectApplied = true;
        break;
    }

    if (effectApplied) {
        m_ItemInventory->UseSelectedItem();  
    }
}
void PLAYER::ApplyKnockback(Vector3 direction, float force) {
    // 检查冷却
    if (m_KnockbackCooldownTimer > 0.0f) {
        return; // 冷却中，忽略击退
    }

    if (direction.length() < 0.1f) return;

    direction.normalize();
    direction.y = 0.0f; // 只在水平方向击退

    m_IsKnockedBack = true;
    m_KnockbackVelocity = direction * force;
    m_KnockbackTimer = m_KnockbackDuration;
    m_KnockbackCooldownTimer = m_KnockbackCooldown;

    printf(" Player knockback applied: force=%.2f, velocity=(%.2f, %.2f, %.2f)\n",
        force, m_KnockbackVelocity.x, m_KnockbackVelocity.y, m_KnockbackVelocity.z);
}

void PLAYER::UpdateKnockback() {
    float deltaTime = Manager::GetDeltaTime();

    // 应用击退速度
    Vector3 knockbackMovement = m_KnockbackVelocity * deltaTime;
    Vector3 newPosition = m_Position + knockbackMovement;

    // 检查是否可以移动(复用CanMoveTo)
    if (CanMoveTo(newPosition)) {
        m_Position.x = newPosition.x;
        m_Position.z = newPosition.z;
        // 保持固定高度
        m_Position.y = m_UseFixedHeight ? m_FixedHeight : newPosition.y;
    }

    // 衰减击退速度
    m_KnockbackVelocity = m_KnockbackVelocity * (1.0f - m_KnockbackDecay * deltaTime);

    // 更新计时器
    m_KnockbackTimer -= deltaTime;

    // 检查是否结束击退
    if (m_KnockbackTimer <= 0.0f || m_KnockbackVelocity.length() < 0.01f) {
        m_IsKnockedBack = false;
        m_KnockbackVelocity = Vector3::Zero();
        m_KnockbackTimer = 0.0f;

        static int endCount = 0;
        if (++endCount % 5 == 0) {
            printf(" Knockback ended\n");
        }
    }
}
bool PLAYER::CanMoveToTerrain(const Vector3& targetPos) {
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    if (!terrain) {
        return true;  // 没有地形就自由移动
    }
   
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 检测地形边界
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float terrainRadius = terrain->GetTerrainRadius();
    Vector3 center = terrain->GetTerrainWorldCenter();

    float distance = sqrtf(
        (targetPos.x - center.x) * (targetPos.x - center.x) +
        (targetPos.z - center.z) * (targetPos.z - center.z)
    );

    // 距离太远，超出地形
    if (distance > terrainRadius * 0.95f) {
        return false;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 2. 检测坡度和悬崖
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    float currentHeight = terrain->GetHeightAt(m_Position.x, m_Position.z);
    float targetHeight = terrain->GetHeightAt(targetPos.x, targetPos.z);
    float heightDiff = targetHeight - currentHeight;

    // === 放宽的阈值 ===
    const float maxClimbHeight = 4.5f;   
    const float maxFallHeight = 4.0f;    
    const float cliffThreshold = 5.0f;
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 悬崖检测
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (heightDiff < -cliffThreshold) {
        // 前方是悬崖！
        return false;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 4. 陡坡检测
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (heightDiff > maxClimbHeight) {
        // 太陡的上坡
        return false;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 5. 正常下坡检测
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (heightDiff < -maxFallHeight && heightDiff > -cliffThreshold) {
        // 下坡太陡但不是悬崖
        return false;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 6. 前方悬崖预测（提前检测）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Vector3 moveDir = targetPos - m_Position;
    float moveDistance = sqrtf(moveDir.x * moveDir.x + moveDir.z * moveDir.z);

    if (moveDistance > 0.1f) {
        // 检测前方2倍距离处
        moveDir.x /= moveDistance;
        moveDir.z /= moveDistance;

        Vector3 lookAhead;
        lookAhead.x = targetPos.x + moveDir.x * 1.0f;  // 前方1米
        lookAhead.z = targetPos.z + moveDir.z * 1.0f;

        float lookAheadHeight = terrain->GetHeightAt(lookAhead.x, lookAhead.z);
        float lookAheadDiff = lookAheadHeight - targetHeight;

        // 如果前方有悬崖，提前阻止
        if (lookAheadDiff < -cliffThreshold * 0.7f) {
            return false;
        }
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 7. 路径平滑度检测（放宽条件）
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (fabs(heightDiff) > 3.0f) {  // ⬆️ 从2.0提高到3.0
        // 对于较大高度差，检查中间点
        Vector3 midPoint;
        midPoint.x = (m_Position.x + targetPos.x) * 0.5f;
        midPoint.z = (m_Position.z + targetPos.z) * 0.5f;

        float midHeight = terrain->GetHeightAt(midPoint.x, midPoint.z);
        float maxMidHeight = fmaxf(currentHeight, targetHeight) + 2.5f;  // ⬆️ 从1.5提高到2.5

        // 中间有很高的凸起
        if (midHeight > maxMidHeight) {
            return false;
        }
    }

    return true;
}

bool PLAYER::TrySmoothClimb(const Vector3& currentPos, const Vector3& targetPos, Vector3& outPos) {
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    if (!terrain) {
        return false;
    }

    // 计算移动方向
    Vector3 moveDir = targetPos - currentPos;
    float distance = sqrtf(moveDir.x * moveDir.x + moveDir.z * moveDir.z);

    if (distance < 0.001f) {
        return false;
    }

    moveDir.x /= distance;
    moveDir.z /= distance;
    moveDir.y = 0.0f;

    //  增加尝试次数，减小步长
    const float distanceReduction[] = {
        0.95f,  // 95%距离
        0.85f,  // 85%距离
        0.75f,  // 75%距离
        0.6f,   // 60%距离
        0.45f,  // 45%距离
        0.3f,   // 30%距离
        0.15f   // 15%距离（最小）
    };

    for (float factor : distanceReduction) {
        float testDistance = distance * factor;
        Vector3 testPos = currentPos;
        testPos.x += moveDir.x * testDistance;
        testPos.z += moveDir.z * testDistance;

        // 使用地形检测
        if (CanMoveToTerrain(testPos)) {
            outPos = testPos;

            return true;
        }
    }

    return false;
}

Vector3 PLAYER::FindBestSlideDirection(const Vector3& attemptedMovement) {
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 尝试沿X轴滑动
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Vector3 xSlide(attemptedMovement.x, 0.0f, 0.0f);
    Vector3 testPosX = m_Position + xSlide;

    if (CanMoveToTerrain(testPosX)) {
        return xSlide;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 2. 尝试沿Z轴滑动
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Vector3 zSlide(0.0f, 0.0f, attemptedMovement.z);
    Vector3 testPosZ = m_Position + zSlide;

    if (CanMoveToTerrain(testPosZ)) {
        return zSlide;
    }

    const float angles[] = {
        15.0f, -15.0f,   // 小角度
        30.0f, -30.0f,   // 中小角度
        45.0f, -45.0f,   // 对角线
        60.0f, -60.0f,   // 中大角度
        75.0f, -75.0f    // 大角度
    };

    float moveLength = sqrtf(attemptedMovement.x * attemptedMovement.x +
        attemptedMovement.z * attemptedMovement.z);

    if (moveLength < 0.001f) {
        return Vector3::Zero();
    }

    float moveAngle = atan2f(attemptedMovement.x, attemptedMovement.z);

    for (float angleOffset : angles) {
        float testAngle = moveAngle + (angleOffset * XM_PI / 180.0f);

        Vector3 testDir;
        testDir.x = sinf(testAngle) * moveLength;
        testDir.y = 0.0f;
        testDir.z = cosf(testAngle) * moveLength;

        Vector3 testPos = m_Position + testDir;

        if (CanMoveToTerrain(testPos)) {
            return testDir;
        }
    }

    const float distanceFactors[] = { 0.7f, 0.5f, 0.3f, 0.2f };

    for (float factor : distanceFactors) {
        Vector3 reducedMove = attemptedMovement * factor;
        Vector3 testPosReduced = m_Position + reducedMove;

        if (CanMoveToTerrain(testPosReduced)) {
            return reducedMove;
        }
    }

    return Vector3::Zero();
}

bool PLAYER::ConsumeEnergy(float amount) {
    if (m_CurrentEnergy >= amount) {
        m_CurrentEnergy -= amount;

        // 限制不低于0
        if (m_CurrentEnergy < 0) {
            m_CurrentEnergy = 0;
        }

        // 更新UI
        if (m_EnergyBar) {
            m_EnergyBar->SetEnergy(m_CurrentEnergy, m_MaxEnergy);
        }


        return true;
    }

    // 能量不足
    return false;
}

void PLAYER::RestoreEnergy(float amount) {
    m_CurrentEnergy += amount;

    if (m_CurrentEnergy > m_MaxEnergy) {
        m_CurrentEnergy = m_MaxEnergy;
    }

    // 更新UI
    if (m_EnergyBar) {
        m_EnergyBar->SetEnergy(m_CurrentEnergy, m_MaxEnergy);
    }
}
void PLAYER::TriggerDeath()
{
    if (m_IsDying) return;

    m_IsDying = true;
    m_DeathTimer = 0.0f;
    m_DeathAnimCurrentFrame = 0;
	m_RespawnTriggered = false;
    // 禁用碰撞体
    if (m_PlayerBodyCollider) {
        m_PlayerBodyCollider->SetActive(false);
    }

    FlyingSword* sword = GetFlyingSword();
    if (sword && !sword->GetDestroy()) {
        sword->FlyAway();
    }

}
void PLAYER::UpdateDeath(float deltaTime)
{
    m_DeathTimer += deltaTime;

    static int debugCounter = 0;
    if (++debugCounter % 30 == 0) {
        printf("[Death] Timer: %.2f / %.2f, Frame: %d / %d, Triggered: %s\n",
            m_DeathTimer, m_DeathAnimDuration,
            m_DeathAnimCurrentFrame, m_DeathAnimFrameCount,
            m_RespawnTriggered ? "YES" : "NO");
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段1: 播放死亡动画
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_DeathTimer < m_DeathAnimDuration) {
        if (m_AnimationModel) {
            // 更新死亡动画帧
            if (m_DeathAnimCurrentFrame < m_DeathAnimFrameCount - 1) {
                m_DeathAnimCurrentFrame++;
            }

            m_AnimationModel->Update("Dying", m_DeathAnimCurrentFrame);
        }

        // 阴影位置更新
        if (m_Shadow) {
            m_Shadow->SetPosition(m_Position - Vector3(0.0f, 2.0f, 0.0f));
        }

        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段2: 死亡动画播完,触发重生
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
	if (!m_RespawnTriggered){
        printf("[Player Death] Animation complete (%.2fs), triggering respawn...\n",
            m_DeathTimer);
        
        // 播放最后一帧
        if (m_AnimationModel && m_DeathAnimCurrentFrame>0) {
            int lastFrame = m_DeathAnimFrameCount - 1;
            m_AnimationModel->Update("Dying", lastFrame);
        }
        FadeManager* fadeManager = Manager::GetFadeManager();
        //触发FadeOut和重生
        if (!fadeManager) {
            printf("[Player Death] ERROR: FadeManager not found!\n");
            Respawn();
            m_RespawnTriggered = true;
            return;
        }

        if (fadeManager->IsFading()) {
            printf("[Player Death] WARNING: FadeManager already fading!\n");
            return;
        }

        printf("[Player Death] Starting fade-out-in sequence...\n");
         //使用 StartFadeOutIn
            fadeManager->StartFadeOutIn(
                1.5f,      // fadeSpeed - 淡出淡入速度
                0.3f,      // middleDelay - 中间黑屏停留时间

                // onMiddle 回调 - 黑屏时执行重生逻辑
                [this]() {
                    printf("[Player Death] Fade-out complete, calling Respawn()...\n");
                    Respawn();
                },

                //onComplete 回调 - 淡入完成
                [this]() {
                    printf("[Player Death] Fade-in complete, ready to fight!\n");
                    m_RespawnTriggered = false;  // 重置标记
                }
            );

            m_RespawnTriggered = true;
            printf("[Player Death] Fade sequence started, m_RespawnTriggered set to true\n");
        }
    else{
        static int waitCounter = 0;
        if (++waitCounter % 60 == 0) {
            printf("[Player Death] Waiting for fade to complete...\n");
        }
    }

}
void PLAYER::Respawn() {
    printf("\n");
    printf("╔════════════════════════════════════════╗\n");
    printf("║       PLAYER RESPAWNING                ║\n");
    printf("╚════════════════════════════════════════╝\n");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. 重置玩家状态
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_IsDying = false;
    m_DeathTimer = 0.0f;
    m_DeathAnimCurrentFrame = 0;

    // 恢复生命和能量
    m_CurrentHealth = m_MaxHealth;
    m_CurrentEnergy = m_MaxEnergy;

    printf("  Health restored: %d/%d\n", m_CurrentHealth, m_MaxHealth);
    printf("  Energy restored: %.0f/%.0f\n", m_CurrentEnergy, m_MaxEnergy);

    // 更新UI
    if (m_HealthBar) {
        m_HealthBar->SetHealth(m_CurrentHealth, m_MaxHealth);
    }
    if (m_EnergyBar) {
        m_EnergyBar->SetEnergy(m_CurrentEnergy, m_MaxEnergy);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 2. 调用GameManager传送
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    GameManager* gameManager = Manager::GetScene()->GetGameObject<GameManager>();
    if (gameManager) {
        printf("  Calling GameManager::DebugTeleportToBoss()...\n");
        gameManager->DebugTeleportToBoss();
    }
    else {
        printf("ERROR: GameManager not found!\n");
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. 重新激活碰撞体
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_PlayerBodyCollider) {
        m_PlayerBodyCollider->SetActive(true);
        printf("  Collider reactivated\n");
    }
    FlyingSword* sword = GetFlyingSword();
    if (sword && !sword->GetDestroy()) {
        sword->FlyBack();
        printf("  Flying Sword returning to player\n");
    }
    printf("════════════════════════════════════════\n");
    printf("  Respawn complete!\n");
    printf("  Position: (%.1f, %.1f, %.1f)\n",
        m_Position.x, m_Position.y, m_Position.z);
    printf("════════════════════════════════════════\n\n");
}

void PLAYER::PrintDetailedPosition() {
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    float groundHeight = 0.0f;
    if (terrain) {
        groundHeight = terrain->GetHeightAt(m_Position.x, m_Position.z);
    }

    printf("\n========== PlayerDetailed ==========\n");
    printf(" (Position):\n");
    printf("  X: %.2f\n", m_Position.x);
    printf("  Y: %.2f\n", m_Position.y);
    printf("  Z: %.2f\n", m_Position.z);
    printf("\n");
    printf(" (Rotation):\n");
    printf("  X: %.2f (%.1f°)\n", m_Rotation.x, m_Rotation.x * 180.0f / XM_PI);
    printf("  Y: %.2f (%.1f°)\n", m_Rotation.y, m_Rotation.y * 180.0f / XM_PI);
    printf("  Z: %.2f (%.1f°)\n", m_Rotation.z, m_Rotation.z * 180.0f / XM_PI);
    printf("\n");
    printf("terrain:\n");
    printf("  groundHeight: %.2f\n", groundHeight);
    printf("  groundHeightFrom: %.2f\n", m_Position.y - groundHeight);
    printf("\n");
    printf("life: %d / %d\n", m_CurrentHealth, m_MaxHealth);
    printf("==================================\n\n");
}