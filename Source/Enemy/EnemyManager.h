// EnemyManager.h - 敌人实例管理器
#pragma once
#include "FrameWork\gameObject.h"
#include <vector>
#include "Enemy\EnemyConfig.h"
#include "MapFramework\AreaConfig.h"
#include "Combat\CombatConfig.h"


class Enemy;


class EnemyManager {
private:
    static EnemyManager* s_Instance;

    // 当前活跃的敌人实例列表
    std::vector<Enemy*> m_ActiveEnemies;

    float m_PositionTrackTimer;

    EnemyManager();
    ~EnemyManager();

public:
    // ========== 单例接口 ==========
    static EnemyManager* GetInstance();
    static void DestroyInstance();

    // ========== 敌人注册管理 ==========

    void RegisterEnemy(Enemy* enemy);
    void UnregisterEnemy(Enemy* enemy);
    void OnEnemyKilled(Enemy* enemy);

    // 清理所有敌人实例
    void ClearAllEnemies();

   
    // EnemyManager.cpp
    int GetActiveEnemyCount() const { return static_cast<int>(m_ActiveEnemies.size());
    }
    int GetNormalEnemyCount() const;

    int GetEliteEnemyCount() const;

    bool HasEliteEnemies() const;

    void SpawnEnemiesFromConfig(const QuadrantStaticConfig* config);

    bool AreAllGuardiansDefeated(const QuadrantStaticConfig* config);

    Enemy* CreateEnemy(EnemyVariant variant);

    int GetAliveEnemyCount() const;
    // ========== 调试接口 ==========

    void PrintEnemyStatus() const;
};