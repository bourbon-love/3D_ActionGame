// EnemyManager.cpp 
#include "EnemyManager.h"
#include "FrameWork\GameManager.h"
#include "Enemy.h"
#include "Combat\CombatController.h"
#include <algorithm>
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "EliteEnemy.h"
#include "BossEnemy.h"
#include "MapFramework/AreaManager.h"

EnemyManager* EnemyManager::s_Instance = nullptr;

// ========== 构造/析构 ==========

EnemyManager::EnemyManager() {
    m_PositionTrackTimer = 0.0f;
}

EnemyManager::~EnemyManager() {
    m_ActiveEnemies.clear();
}

// ========== 单例接口 ==========

EnemyManager* EnemyManager::GetInstance() {
    if (!s_Instance) {
        s_Instance = new EnemyManager();
    }
    return s_Instance;
}

void EnemyManager::DestroyInstance() {
    if (s_Instance) {
        delete s_Instance;
        s_Instance = nullptr;
    }
}

// ========== 敌人注册管理 ==========

void EnemyManager::RegisterEnemy(Enemy* enemy) {
    if (!enemy) return;

    m_ActiveEnemies.push_back(enemy);

}

void EnemyManager::UnregisterEnemy(Enemy* enemy) {
    if (!enemy) return;

    auto it = std::find(m_ActiveEnemies.begin(), m_ActiveEnemies.end(), enemy);
    if (it != m_ActiveEnemies.end()) {
        m_ActiveEnemies.erase(it);
    }
}

void EnemyManager::OnEnemyKilled(Enemy* enemy) {
    if (!enemy) return;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Boss特殊处理 - 不触发区域检查
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    Boss* boss = dynamic_cast<Boss*>(enemy);
    if (boss) {
        printf("[EnemyManager] Boss killed, Boss will handle game end\n");

        // 只通知GameManager
        GameManager* gameManager = Manager::GetScene()->GetGameObject<GameManager>();
        if (gameManager) {
            gameManager->OnEnemyKilled();
        }

        printf("EnemyManager: Boss killed, skipping area logic\n");
        return;  
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 普通敌人/精英处理
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    GameManager* gameManager = Manager::GetScene()->GetGameObject<GameManager>();
    if (gameManager) {
        gameManager->OnEnemyKilled();
    }

    if (enemy->IsGuardian()) {
        printf("[EnemyManager]  Guardian killed! Triggering immediate area check...\n");

        AreaManager* areaManager = AreaManager::GetInstance();
        if (areaManager && gameManager) {
            if (areaManager->IsCurrentQuadrantCleared()) {
                printf("[EnemyManager]  Area cleared immediately!\n");
                areaManager->OnQuadrantCleared(areaManager->GetActiveQuadrant());
                gameManager->TriggerDelayedTransition(2.0f);
            }
        }
    }

    printf("EnemyManager: enemy killed [last: %d]\n", GetActiveEnemyCount());
}

void EnemyManager::ClearAllEnemies() {

    for (Enemy* enemy : m_ActiveEnemies) {
        if (enemy) {
            enemy->SetDestroy();
        }
    }

    m_ActiveEnemies.clear();
}

// ========== 查询接口 ==========

int EnemyManager::GetNormalEnemyCount() const {
    int count = 0;
    for (Enemy* enemy : m_ActiveEnemies) {
        if (enemy && !enemy->IsElite()) {
            count++;
        }
    }
    return count;
}

int EnemyManager::GetEliteEnemyCount() const {
    int count = 0;
    for (Enemy* enemy : m_ActiveEnemies) {
        if (enemy && enemy->IsElite()) {
            count++;
        }
    }
    return count;
}

bool EnemyManager::HasEliteEnemies() const {
    return GetEliteEnemyCount() > 0;
}

void EnemyManager::SpawnEnemiesFromConfig(const QuadrantStaticConfig* config)
{
    if (!config) {
        return;
    }


    for (const auto& enemyConfig : config->enemies) {
        // 创建敌人
        Enemy* enemy = CreateEnemy(enemyConfig.variant);
        if (!enemy) {
            continue;
        }

        if (enemyConfig.patrolType != PatrolType::NONE) {
            enemy->SetAIBehavior(AIBehavior::PATROL);
        }
        else {
            enemy->SetAIBehavior(AIBehavior::ZONE_GUARD);
        }

        enemy->SetPosition(enemyConfig.position);
        enemy->SetSpawnPosition(enemyConfig.position);

        enemy->SetPatrolCenter(enemyConfig.patrolCenter);
        enemy->SetPatrolRadius(enemyConfig.patrolRadius);
        enemy->SetPatrolType(enemyConfig.patrolType); 

        // 设置守门员标记
        enemy->SetIsGuardian(enemyConfig.isGuardian);
        enemy->ActivateCollider();
    }
}

bool EnemyManager::AreAllGuardiansDefeated(const QuadrantStaticConfig* config) {
    if (!config) {
        printf("[EnemyManager]  AreAllGuardiansDefeated: config is null\n");
        return false; 
    }

    // 配置中获取应该有的守门员数量
    int expectedGuardianCount = 0;
    for (const auto& enemyConfig : config->enemies) {
        if (enemyConfig.isGuardian) {
            expectedGuardianCount++;
        }
    }

    if (expectedGuardianCount == 0) {
        printf("[EnemyManager]  No guardians configured in '%s'\n", config->name);
        return true;  // 没有守门员的区域直接算完成
    }

    // 检查当前活着的守门员数量
    int aliveGuardians = 0;
    int foundGuardians = 0;


    for (Enemy* enemy : m_ActiveEnemies) {
        if (!enemy) continue;

        if (enemy->IsGuardian()) {
            foundGuardians++;

            if (enemy->IsAlive()) {
                aliveGuardians++;
                printf("   Guardian %d: ALIVE (HP: %d)\n", foundGuardians, enemy->GetHealth());
            }
            else {
                printf("   Guardian %d: DEFEATED\n", foundGuardians);
            }
        }
    }


    bool allDefeated = (aliveGuardians == 0) && (expectedGuardianCount > 0);

    //if (allDefeated) {
    //    printf("   All guardians defeated!\n\n");
    //}
    //else if (aliveGuardians > 0) {
    //    printf("   %d guardian(s) still alive\n\n", aliveGuardians);
    //}
    //else {
    //    printf("   Waiting for guardian status to update...\n\n");
    //}

    return allDefeated;
}

Enemy* EnemyManager::CreateEnemy(EnemyVariant variant) {
    Scene* scene = Manager::GetScene();
    if (!scene) {
        return nullptr;
    }

    printf("\n EnemyManager::CreateEnemy(%s)\n", GetEnemyVariantName(variant));

    Enemy* enemy = nullptr;

    // 根据类型创建不同的敌人类
    switch (variant) {
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 普通敌人
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    case EnemyVariant::SOLDIER_A:
    case EnemyVariant::SOLDIER_B:
    case EnemyVariant::SOLDIER_C:
        enemy = scene->AddGameObject<Enemy>(1);
        if (enemy) {
            enemy->SetEnemyVariant(variant);
            enemy->SetEnemyCategory(EnemyCategory::NORMAL);
            enemy->SetIsElite(false);
        }
        break;

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // 精英敌人
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    case EnemyVariant::ELITE_MUTANT:
    case EnemyVariant::ELITE_ASSASSIN:
        {
            Elite* elite = scene->AddGameObject<Elite>(1);
            if (elite) {
                elite->SetEliteVariant(variant);
                
                enemy = elite;
            }
        }
        break;

        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        // Boss
        // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    case EnemyVariant::BOSS_TITAN:
        {
            Boss* boss = scene->AddGameObject<Boss>(1);
            if (boss) {
                enemy = boss;
            }
        }
        break;

    default:
        return nullptr;
    }

    if (!enemy) {
        return nullptr;
    }

    if (!enemy->GetAnimationModel()) {
        printf("enemy AnimationModel is null! type: %s\n",
            GetEnemyVariantName(variant));
    }

    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");


    return enemy;
}



int EnemyManager::GetAliveEnemyCount() const {
    int count = 0;
    for (Enemy* enemy : m_ActiveEnemies) {  
        if (enemy && enemy->IsAlive()) {
            count++;
        }
    }
    return count;
}
// ========== 调试接口 ==========

void EnemyManager::PrintEnemyStatus() const {
    printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("enemy state\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("totle: %d\n", GetActiveEnemyCount());
    printf("normal: %d\n", GetNormalEnemyCount());
    printf("elite: %d\n", GetEliteEnemyCount());
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
}