// CombatConfig.h - 统一的战斗配置文件
#pragma once

#include "Framework\vector3.h"
#include "Enemy\EnemyConfig.h"
#include "MapFramework\AreaConfig.h"
#include <string>

// ========== 敌人基础属性配置 ==========
struct EnemyBaseStats {
    int health;
    int damage;
    float moveSpeed;
    int armor;
    float attackRange;

    EnemyBaseStats(int h = 100, int d = 10, float s = 0.02f, int a = 0, float r = 3.0f)
        : health(h), damage(d), moveSpeed(s), armor(a), attackRange(r) {
    }
};

extern const EnemyBaseStats ENEMY_BASE_STATS[6];

// ========== AI 行为配置 ==========
struct AIBehaviorConfig {
    AIBehavior defaultBehavior;
    float guardRadius;
    float alertRadius;
    float returnSpeed;

    AIBehaviorConfig(AIBehavior behavior, float guard, float alert, float returnSpd = 0.5f)
        : defaultBehavior(behavior), guardRadius(guard), alertRadius(alert), returnSpeed(returnSpd) {
    }
};

// ========== 敌人波次配置（旧的波次生成系统，可选）==========
struct EnemyWaveConfig {
    int count;
    EnemyVariant type;
    float firstSpawnDelay;
    float spawnInterval;

    EnemyWaveConfig(int c = 0, EnemyVariant t = static_cast<EnemyVariant>(0),
        float delay = 0.0f, float interval = 0.5f)
        : count(c), type(t), firstSpawnDelay(delay), spawnInterval(interval) {
    }
};

// ========== 象限战斗配置（旧的波次系统，保留兼容）==========
struct QuadrantCombatConfig {
    ActiveQuadrant quadrant;
    int difficultyLevel;
    std::string name;
    std::string description;
    EnemyWaveConfig normalWave;
    EnemyWaveConfig eliteWave;
    AIBehaviorConfig aiConfig;
    bool isBossZone;
    float phaseTransitionDelay;
};

extern const QuadrantCombatConfig QUADRANT_COMBAT_CONFIGS[4];

// ========== 全局战斗参数 ==========
struct GlobalCombatParams {
    float cameraFocusDuration;
    float phaseTransitionDelay;
    int maxConcurrentEnemies;
    float eliteSpawnEffectDuration;

    GlobalCombatParams()
        : cameraFocusDuration(2.0f)
        , phaseTransitionDelay(2.0f)
        , maxConcurrentEnemies(20)
        , eliteSpawnEffectDuration(1.5f)
    {
    }
};

extern const GlobalCombatParams GLOBAL_COMBAT_PARAMS;

// ========== 辅助函数声明 ==========

// 旧的波次系统辅助函数（保留兼容）
const QuadrantCombatConfig* GetQuadrantCombatConfig(ActiveQuadrant quadrant);
const EnemyBaseStats* GetEnemyBaseStats(EnemyVariant variant);
int GetQuadrantDifficulty(ActiveQuadrant quadrant);
int GetQuadrantTotalEnemyCount(ActiveQuadrant quadrant);
bool IsQuadrantBossZone(ActiveQuadrant quadrant);
void PrintQuadrantCombatInfo(ActiveQuadrant quadrant);