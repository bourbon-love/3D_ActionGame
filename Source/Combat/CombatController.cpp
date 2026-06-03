// CombatController.cpp - 战斗控制器实现
#include "Combat\CombatController.h"

#include "Enemy\Enemy.h"
#include "Enemy\EliteEnemy.h"
#include "Enemy\EnemyManager.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "MapFramework\AreaManager.h"
#include "MapFramework\Terrain.h"
#include "FrameWork\Camera.h"
#include <cmath>
#include "Enemy\EnemyConfig.h"
#include "Enemy\BossEnemy.h"
#include "FrameWork\GameManager.h"

CombatController* CombatController::s_Instance = nullptr;

// ========== 单例管理 ==========

CombatController* CombatController::GetInstance() {
    if (!s_Instance) {
        s_Instance = new CombatController();
    }
    return s_Instance;
}

void CombatController::DestroyInstance() {
    printf("CombatController::DestroyInstance() - Start\n");
    if (s_Instance) {
        printf("  -> Clearing containers\n");
        s_Instance->m_SpawnQueue.clear();
        s_Instance->m_CurrentConfig = nullptr;
         
        printf("  -> Deleting instance\n");
        delete s_Instance;
        s_Instance = nullptr;

        printf("CombatController::DestroyInstance() - Complete\n");
    }
}

// ========== 构造/析构 ==========

CombatController::CombatController()
    : m_CurrentQuadrant(ActiveQuadrant::NONE)
    , m_CurrentPhase(CombatPhase::INACTIVE)
    , m_CurrentConfig(nullptr)
    , m_NormalEnemiesKilled(0)
    , m_EliteEnemiesKilled(0)
    , m_PhaseTransitionTimer(0.0f)
{
    m_Stats.Reset();
}

CombatController::~CombatController() {
    printf("CombatController::~CombatController() - Start\n");
    m_SpawnQueue.clear();
    m_CurrentConfig = nullptr;
    printf("CombatController::~CombatController() - Complete\n");
    //ClearAllEnemies();
}

// ========== 主要接口实现 ==========

void CombatController::ActivateQuadrant(ActiveQuadrant quadrant) {
   
    // 1. 加载配置
    m_CurrentConfig = GetQuadrantCombatConfig(quadrant);
    if (!m_CurrentConfig) {
        printf("❌ warring：can not find %d area config\n", static_cast<int>(quadrant));
        return;
    }

    // 2. 设置状态
    m_CurrentQuadrant = quadrant;
    m_NormalEnemiesKilled = 0;
    m_EliteEnemiesKilled = 0;
    m_Stats.Reset();
    m_PhaseTransitionTimer = 0.0f;

    // 3. 清理旧敌人
    ClearAllEnemies();
    m_SpawnQueue.clear();

    
    // 5. 决定战斗阶段
    if (m_CurrentConfig->isBossZone) {
        m_CurrentPhase = CombatPhase::BOSS_FIGHT;
        QueueEliteWave();  
    }
    else {
        m_CurrentPhase = CombatPhase::NORMAL_WAVE;
        printf("\n⚔️  普通战斗模式\n");
        printf("   普通敌人: %d 个 %s\n",
            m_CurrentConfig->normalWave.count,
            GetEnemyVariantName(m_CurrentConfig->normalWave.type));
        printf("   精英敌人: %d 个 %s\n",
            m_CurrentConfig->eliteWave.count,
            GetEnemyVariantName(m_CurrentConfig->eliteWave.type));

        QueueNormalWave();
    }

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║        战斗开始！                      ║\n");
    printf("╚══════════════════════════════════════╝\n\n");
}

void CombatController::Update(float deltaTime) {
    if (m_CurrentPhase == CombatPhase::INACTIVE ||
        m_CurrentPhase == CombatPhase::COMPLETED) {
        return;
    }


    static int frameCount = 0;
    if (frameCount % 60 == 0) {  // 每秒打印一次
        printf("[Debug] CombatController::Update() 队列大小: %d, deltaTime: %.4f\n",
            m_SpawnQueue.size(), deltaTime);
    }
    frameCount++;


    // 1. 更新统计
    m_Stats.combatDuration += deltaTime;

    // 2. 处理生成队列
    ProcessSpawnQueue(deltaTime);

    // 3. 处理阶段转换
    if (m_CurrentPhase == CombatPhase::PHASE_TRANSITION) {
        m_PhaseTransitionTimer -= deltaTime;
        if (m_PhaseTransitionTimer <= 0.0f) {
            AdvancePhase();
        }
        return;
    }

    // 4. 检查阶段完成
    CheckPhaseCompletion();
}

void CombatController::DeactivateCombat() {
    printf("⏹️  停用战斗系统\n");
    m_CurrentPhase = CombatPhase::INACTIVE;
    ClearAllEnemies();
    m_SpawnQueue.clear();
}

// ========== 敌人管理实现 ==========

void CombatController::OnEnemyKilled(Enemy* enemy) {
    if (!enemy) return;

    bool isElite = enemy->IsElite();

    if (isElite) {
        m_EliteEnemiesKilled++;
        m_Stats.eliteEnemiesKilled++;
    }
    else {
        m_NormalEnemiesKilled++;
        m_Stats.normalEnemiesKilled++;
    }

    m_Stats.totalEnemiesKilled++;
    GameManager* gameManager = Manager::GetScene()->GetGameObject<GameManager>();
    if (gameManager) {
        gameManager->OnEnemyKilled();
    }

    CheckPhaseCompletion();
}


void CombatController::ClearAllEnemies() {
    
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        enemyManager->ClearAllEnemies();
    }
}

// ========== 敌人生成实现 ==========

void CombatController::QueueNormalWave() {

    float currentDelay = m_CurrentConfig->normalWave.firstSpawnDelay;

    for (int i = 0; i < m_CurrentConfig->normalWave.count; i++) {
        Vector3 spawnPos = GetQuadrantSpawnPosition();

        SpawnRequest request(
            m_CurrentConfig->normalWave.type,
            spawnPos,
            currentDelay,
            false  
        );

        m_SpawnQueue.push_back(request);

        printf("  [%d] 延迟: %.1fs | 位置: (%.1f, %.1f, %.1f)\n",
            i + 1, currentDelay, spawnPos.x, spawnPos.y, spawnPos.z);

        currentDelay += m_CurrentConfig->normalWave.spawnInterval;
    }

    m_Stats.normalEnemiesSpawned = m_CurrentConfig->normalWave.count;
    printf("✅ 已准备 %d 个普通敌人\n", m_CurrentConfig->normalWave.count);
}

void CombatController::QueueEliteWave() {
    printf("\n👤 准备生成精英敌人波次...\n");

    float currentDelay = m_CurrentConfig->eliteWave.firstSpawnDelay;

    for (int i = 0; i < m_CurrentConfig->eliteWave.count; i++) {
        Vector3 spawnPos = GetQuadrantSpawnPosition();

        SpawnRequest request(
            m_CurrentConfig->eliteWave.type,
            spawnPos,
            currentDelay,
            true  // 是精英
        );

        m_SpawnQueue.push_back(request);

        printf("  [精英 %d] 延迟: %.1fs | 位置: (%.1f, %.1f, %.1f)\n",
            i + 1, currentDelay, spawnPos.x, spawnPos.y, spawnPos.z);

        currentDelay += 1.0f;  // 精英之间至少间隔1秒
    }

    m_Stats.eliteEnemiesSpawned = m_CurrentConfig->eliteWave.count;
    printf("✅ 已准备 %d 个精英敌人\n", m_CurrentConfig->eliteWave.count);
}

void CombatController::ProcessSpawnQueue(float deltaTime) {
    if (m_SpawnQueue.empty()) return;


    printf("[Debug] ProcessSpawnQueue: 队列大小=%d, deltaTime=%.4f\n",
        m_SpawnQueue.size(), deltaTime);


    for (size_t i = 0; i < m_SpawnQueue.size(); ) {
        SpawnRequest& request = m_SpawnQueue[i];
        request.remainingTime -= deltaTime;

        printf("  [%d] 剩余时间: %.2f -> %.2f\n",
            i, request.remainingTime + deltaTime, request.remainingTime);


        if (request.remainingTime <= 0.0f) {
            // 时间到，生成敌人
            printf("  ✨ 时间到！生成敌人\n");
            Enemy* enemy = SpawnEnemyImmediate(request);
            // 从队列移除
            m_SpawnQueue.erase(m_SpawnQueue.begin() + i);
        }
        else {
            i++;
        }
    }
}

Enemy* CombatController::SpawnEnemyImmediate(const SpawnRequest& request) {
    Enemy* enemy = CreateEnemyByType(request.type, request.position);
    if (!enemy) return nullptr;

    ConfigureEnemy(enemy, request);
 
    m_Stats.totalEnemiesSpawned++;

    printf("✨ 生成敌人: %s\n", GetEnemyVariantName(request.type));
    return enemy;
}

// ========== 位置生成实现 ==========

Vector3 CombatController::GetRandomSpawnPosition() const {
    AreaManager* areaManager = AreaManager::GetInstance();
    if (!areaManager || !areaManager->HasActiveArea()) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }

    const BattleArea* area = areaManager->GetMainArea();

    for (int attempt = 0; attempt < 10; attempt++) {
        float angle = (static_cast<float>(rand()) / RAND_MAX) * XM_2PI;
        float distance = (static_cast<float>(rand()) / RAND_MAX) * area->radius * 0.8f;

        Vector3 pos;
        pos.x = area->center.x + cosf(angle) * distance;
        pos.z = area->center.z + sinf(angle) * distance;
        pos.y = area->center.y;

        // 获取地形高度
        Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
        if (terrain) {
            pos.y = terrain->GetHeightAt(pos.x, pos.z) + 1.0f;
        }

        return pos;
    }

    return area->center;
}

Vector3 CombatController::GetQuadrantSpawnPosition() const {
    AreaManager* areaManager = AreaManager::GetInstance();
    if (!areaManager || !areaManager->HasActiveArea()) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }

    // 获取象限中心
    Vector3 quadrantCenter = areaManager->GetQuadrantCenter(m_CurrentQuadrant);

    // 象限半径
    const BattleArea* area = areaManager->GetMainArea();
    float quadrantRadius = area->radius * 0.35f;

    // 在象限内随机生成
    for (int attempt = 0; attempt < 10; attempt++) {
        float angle = (static_cast<float>(rand()) / RAND_MAX) * XM_2PI;
        float distance = (static_cast<float>(rand()) / RAND_MAX) * quadrantRadius;

        Vector3 pos;
        pos.x = quadrantCenter.x + cosf(angle) * distance;
        pos.z = quadrantCenter.z + sinf(angle) * distance;
        pos.y = quadrantCenter.y;

        // 获取地形高度
        Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
        if (terrain) {
            pos.y = terrain->GetHeightAt(pos.x, pos.z) + 1.0f;
        }

        return pos;
    }

    return quadrantCenter;
}

// ========== 敌人创建实现 ==========

Enemy* CombatController::CreateEnemyByType(EnemyVariant type, const Vector3& position) {
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (!enemyManager) return nullptr;

    Enemy* enemy = enemyManager->CreateEnemy(type);
    if (enemy) {
        enemy->SetPosition(position);
    }
    return enemy;
}

void CombatController::ConfigureEnemy(Enemy* enemy, const SpawnRequest& request) {
    if (!enemy || !m_CurrentConfig) return;

    // 1. 应用基础属性
    const EnemyBaseStats* stats = GetEnemyBaseStats(request.type);
    if (stats) {
        enemy->SetMaxHealth(stats->health);
        enemy->SetHealth(stats->health);
        enemy->SetDamage(stats->damage);
        enemy->SetMoveSpeed(stats->moveSpeed);
        enemy->SetArmor(stats->armor);
        enemy->SetAttackRange(stats->attackRange);
    }

    // 2. 配置AI
    enemy->SetAIBehavior(m_CurrentConfig->aiConfig.defaultBehavior);
    enemy->SetSpawnPosition(request.position);
    enemy->SetGuardRadius(m_CurrentConfig->aiConfig.guardRadius);
    enemy->SetAlertRadius(m_CurrentConfig->aiConfig.alertRadius);

    // 3. 分类
    if (request.isElite) {
        enemy->SetEnemyCategory(EnemyCategory::ELITE);
        enemy->SetIsElite(true);
    }
    else {
        enemy->SetEnemyCategory(EnemyCategory::NORMAL);
        enemy->SetIsElite(false);
    }
}

// ========== 阶段控制实现 ==========

void CombatController::CheckPhaseCompletion() {
    switch (m_CurrentPhase) {
    case CombatPhase::NORMAL_WAVE:
        if (m_NormalEnemiesKilled >= m_CurrentConfig->normalWave.count) {
            OnNormalWaveComplete();
        }
        break;

    case CombatPhase::ELITE_WAVE:
        if (m_EliteEnemiesKilled >= m_CurrentConfig->eliteWave.count) {
            OnEliteWaveComplete();
        }
        break;

    case CombatPhase::BOSS_FIGHT:
        if (m_EliteEnemiesKilled >= m_CurrentConfig->eliteWave.count) {
            OnBossFightComplete();
        }
        break;

    default:
        break;
    }
}

void CombatController::AdvancePhase() {
    if (m_CurrentPhase == CombatPhase::PHASE_TRANSITION) {
        m_CurrentPhase = CombatPhase::ELITE_WAVE;
        printf("\n⚡ 进入精英阶段！\n");
        QueueEliteWave();
    }
}

void CombatController::OnNormalWaveComplete() {
    printf("\n✅ 普通敌人波次完成！\n");
    printf("   击杀: %d/%d\n", m_NormalEnemiesKilled, m_CurrentConfig->normalWave.count);

    // 进入阶段转换
    m_CurrentPhase = CombatPhase::PHASE_TRANSITION;
    m_PhaseTransitionTimer = m_CurrentConfig->phaseTransitionDelay;

    printf("⏳ 阶段转换中... (%.1f 秒)\n", m_PhaseTransitionTimer);
}

void CombatController::OnEliteWaveComplete() {
    printf("\n✅ 精英敌人波次完成！\n");
    printf("   击杀: %d/%d\n", m_EliteEnemiesKilled, m_CurrentConfig->eliteWave.count);

    HandleQuadrantVictory();
}

void CombatController::OnBossFightComplete() {
    printf("\n🎉 Boss战胜利！\n");
    HandleQuadrantVictory();
}

void CombatController::HandleQuadrantVictory() {
    m_CurrentPhase = CombatPhase::COMPLETED;

    printf("\n╔══════════════════════════════════════╗\n");
    printf("║       🏆 象限战斗胜利！ 🏆            ║\n");
    printf("║                                      ║\n");
    printf("║   %s\n", m_CurrentConfig->name.c_str());
    printf("╚══════════════════════════════════════╝\n");

    PrintStats();

    OpenNextQuadrantWalls();
    TriggerVictoryCinematic();
}

void CombatController::OpenNextQuadrantWalls() {
    AreaManager* areaManager = AreaManager::GetInstance();
    if (!areaManager) return;

    printf("\n🚪 开启通道...\n");

    switch (m_CurrentQuadrant) {
    case ActiveQuadrant::NORTHWEST:
        printf("   西北区完成 → 开启东侧和南侧通道\n");
        areaManager->OpenWall_NW_NE();
        areaManager->OpenWall_NW_SW();
        break;

    case ActiveQuadrant::NORTHEAST:
        printf("   东北区完成 → 开启南侧通道\n");
        areaManager->OpenWall_NE_SE();
        break;

    case ActiveQuadrant::SOUTHWEST:
        printf("   西南区完成 → 开启东侧通道\n");
        areaManager->OpenWall_SW_SE();
        break;

    case ActiveQuadrant::SOUTHEAST:
        printf("   东南区完成 → 开启全部通道\n");
        areaManager->OpenAllWalls();
        break;

    default:
        break;
    }
}

void CombatController::TriggerVictoryCinematic() {
    AreaManager* areaManager = AreaManager::GetInstance();
    Scene* scene = Manager::GetScene();
    Camera* camera = scene ? scene->GetGameObject<Camera>() : nullptr;

    if (!areaManager || !camera) return;

    Vector3 wallPos;
    bool hasCinematic = false;

    switch (m_CurrentQuadrant) {
    case ActiveQuadrant::NORTHWEST:
        wallPos = areaManager->GetWallPosition_NW_NE();
        hasCinematic = true;
        break;
    case ActiveQuadrant::NORTHEAST:
        wallPos = areaManager->GetWallPosition_NE_SE();
        hasCinematic = true;
        break;
    case ActiveQuadrant::SOUTHWEST:
        wallPos = areaManager->GetWallPosition_SW_SE();
        hasCinematic = true;
        break;
    case ActiveQuadrant::SOUTHEAST:
        wallPos = areaManager->GetMainArea()->center;
        wallPos.y += 25.0f;
        hasCinematic = true;
        break;
    default:
        break;
    }

  /*  if (hasCinematic) {
        printf("🎬 触发摄像机特写\n");
        camera->FocusOnTarget(wallPos, GLOBAL_COMBAT_PARAMS.cameraFocusDuration);
    }*/
}

// ========== 状态查询实现 ==========

int CombatController::GetRemainingNormalEnemies() const {
    if (!m_CurrentConfig) return 0;
    int remaining = m_CurrentConfig->normalWave.count - m_NormalEnemiesKilled;
    return remaining > 0 ? remaining : 0;
}

int CombatController::GetRemainingEliteEnemies() const {
    if (!m_CurrentConfig) return 0;
    int remaining = m_CurrentConfig->eliteWave.count - m_EliteEnemiesKilled;
    return remaining > 0 ? remaining : 0;
}

// ========== 调试方法实现 ==========

void CombatController::PrintStatus() const {
    printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("战斗状态\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("象限: %s\n", m_CurrentConfig ? m_CurrentConfig->name.c_str() : "无");
    printf("阶段: %s\n", GetCombatPhaseName(m_CurrentPhase));
    printf("普通敌人: %d/%d 击杀\n", m_NormalEnemiesKilled,
        m_CurrentConfig ? m_CurrentConfig->normalWave.count : 0);
    printf("精英敌人: %d/%d 击杀\n", m_EliteEnemiesKilled,
        m_CurrentConfig ? m_CurrentConfig->eliteWave.count : 0);
    printf("活跃敌人: %d\n", GetActiveEnemyCount());
    printf("待生成: %d\n", static_cast<int>(m_SpawnQueue.size()));
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
}

void CombatController::PrintStats() const {
    printf("\n📊 战斗统计\n");
    printf("   战斗时长: %.1f 秒\n", m_Stats.combatDuration);
    printf("   总击杀: %d\n", m_Stats.totalEnemiesKilled);
    printf("   普通击杀: %d\n", m_Stats.normalEnemiesKilled);
    printf("   精英击杀: %d\n", m_Stats.eliteEnemiesKilled);
    printf("   完成率: %.0f%%\n",
        (m_Stats.totalEnemiesSpawned > 0)
        ? (static_cast<float>(m_Stats.totalEnemiesKilled) / m_Stats.totalEnemiesSpawned * 100.0f)
        : 0.0f);
}

void CombatController::SkipCurrentPhase() {
    printf("⏩ [调试] 跳过当前阶段\n");

    switch (m_CurrentPhase) {
    case CombatPhase::NORMAL_WAVE:
        m_NormalEnemiesKilled = m_CurrentConfig->normalWave.count;
        CheckPhaseCompletion();
        break;
    case CombatPhase::ELITE_WAVE:
        m_EliteEnemiesKilled = m_CurrentConfig->eliteWave.count;
        CheckPhaseCompletion();
        break;
    case CombatPhase::PHASE_TRANSITION:
        m_PhaseTransitionTimer = 0.0f;
        break;
    default:
        break;
    }
}

void CombatController::ForceCompleteQuadrant() {
    printf("⏩ [调试] 强制完成象限\n");
    m_NormalEnemiesKilled = m_CurrentConfig->normalWave.count;
    m_EliteEnemiesKilled = m_CurrentConfig->eliteWave.count;
    HandleQuadrantVictory();
}

int CombatController::GetActiveEnemyCount() const {
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    return enemyManager ? enemyManager->GetActiveEnemyCount() : 0;
}