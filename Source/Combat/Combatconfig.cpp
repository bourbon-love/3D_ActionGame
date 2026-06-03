// CombatConfig.cpp - 战斗配置实现
#include "CombatConfig.h"
#include "AreaConfig.h"  
#include "EnemyConfig.h" 


const EnemyBaseStats ENEMY_BASE_STATS[6] = {
    EnemyBaseStats(100, 10, 0.02f, 0, 3.0f),     // SOLDIER_A
    EnemyBaseStats(150, 15, 0.018f, 5, 3.0f),    // SOLDIER_B
    EnemyBaseStats(200, 20, 0.015f, 10, 3.0f),   // SOLDIER_C
    EnemyBaseStats(300, 30, 0.025f, 15, 4.0f),   // ELITE_MUTANT
    EnemyBaseStats(280, 40, 0.03f, 10, 3.5f),    // ELITE_ASSASSIN
    EnemyBaseStats(1000, 80, 0.02f, 30, 5.0f)    // BOSS_TITAN
};

const GlobalCombatParams GLOBAL_COMBAT_PARAMS;

// ========== 4个象限的完整配置定义 ==========
const QuadrantCombatConfig QUADRANT_COMBAT_CONFIGS[4] = {

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 象限 1: 西北区 - 新手训练场
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    {
        // 基础信息
        ActiveQuadrant::NORTHWEST,
        1,                                              // 难度等级
        "Northwest Training Ground",                    // 名称
        "初级训练区域，适合熟悉战斗机制",                 // 描述

        // 普通敌人波次配置
        EnemyWaveConfig(
            10,                                         // 数量：10个
            EnemyVariant::SOLDIER_A,                    // 类型：普通士兵A
            0.5f,                                       // 首个延迟：0.5秒
            0.5f                                        // 生成间隔：0.5秒
        ),

    // 精英敌人波次配置
    EnemyWaveConfig(
        1,                                          // 数量：1个
        EnemyVariant::ELITE_MUTANT,                 // 类型：精英变异体
        2.0f,                                       // 延迟：2秒
        0.0f                                        // 间隔：无（只有1个）
    ),

    // AI 配置
    AIBehaviorConfig(
        AIBehavior::ZONE_GUARD,                     // 区域守卫AI
        50.0f,                                      // 守卫半径：50
        60.0f,                                      // 警戒半径：60
        0.5f                                        // 返回速度：0.5倍
    ),

    // 特殊规则
    false,                                          // 不是Boss区
    2.0f                                            // 阶段转换延迟：2秒
},

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 象限 2: 东北区 - 进阶挑战
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
{
    ActiveQuadrant::NORTHEAST,
    2,
    "Northeast Challenge Zone",
    "中级难度，敌人更强且更具侵略性",

    // 普通敌人
    EnemyWaveConfig(
        12,                                         // 数量增加
        EnemyVariant::SOLDIER_B,                    // 重装士兵
        0.4f,                                       // 更快的首个延迟
        0.4f                                        // 更快的生成间隔
    ),

    // 精英敌人
    EnemyWaveConfig(
        1,
        EnemyVariant::ELITE_ASSASSIN,               // 精英刺客
        2.0f,
        0.0f
    ),

    // AI 配置（更大范围）
    AIBehaviorConfig(
        AIBehavior::ZONE_GUARD,
        55.0f,
        65.0f,
        0.5f
    ),

    false,
    2.0f
},

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 象限 3: 西南区 - 困难考验
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
{
    ActiveQuadrant::SOUTHWEST,
    3,
    "Southwest Hard Mode",
    "高难度区域，大量敌人和多个精英",

    // 普通敌人（更多）
    EnemyWaveConfig(
        15,                                         // 15个敌人
        EnemyVariant::SOLDIER_C,                    // 精英士兵C
        0.3f,
        0.3f                                        // 快速生成
    ),

    // 精英敌人（多个）
    EnemyWaveConfig(
        2,                                          // 2个精英！
        EnemyVariant::ELITE_MUTANT,
        1.5f,                                       // 更快出现
        1.0f                                        // 精英间隔
    ),

    // AI 配置（更大范围）
    AIBehaviorConfig(
        AIBehavior::ZONE_GUARD,
        60.0f,
        70.0f,
        0.5f
    ),

    false,
    1.5f                                            // 更快的阶段转换
},

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 象限 4: 东南区 - Boss竞技场
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
{
    ActiveQuadrant::SOUTHEAST,
    4,
    "Southeast Boss Arena",
    "最终挑战：Boss战",

    // 无普通敌人
    EnemyWaveConfig(
        0,                                          // 无普通敌人
        EnemyVariant::SOLDIER_A,                    // 占位
        0.0f,
        0.0f
    ),

    // Boss
    EnemyWaveConfig(
        1,                                          // 1个Boss
        EnemyVariant::BOSS_TITAN,                   // Boss泰坦
        0.0f,                                       // 立即生成
        0.0f
    ),

    // AI 配置（Boss专用）
    AIBehaviorConfig(
        AIBehavior::BOSS,                           // Boss AI
        80.0f,                                      // 大范围
        100.0f,
        0.0f                                        // Boss不返回
    ),

    true,                                           // 是Boss区
    0.0f                                            // 无阶段转换
}
};




const QuadrantCombatConfig* GetQuadrantCombatConfig(ActiveQuadrant quadrant) {
    for (int i = 0; i < 4; i++) {
        if (QUADRANT_COMBAT_CONFIGS[i].quadrant == quadrant) {
            return &QUADRANT_COMBAT_CONFIGS[i];
        }
    }
    return nullptr;
}

const EnemyBaseStats* GetEnemyBaseStats(EnemyVariant variant) {
    int index = static_cast<int>(variant);
    if (index >= 0 && index < 6) {
        return &ENEMY_BASE_STATS[index];
    }
    return nullptr;
}

int GetQuadrantDifficulty(ActiveQuadrant quadrant) {
    auto config = GetQuadrantCombatConfig(quadrant);
    return config ? config->difficultyLevel : 1;
}

int GetQuadrantTotalEnemyCount(ActiveQuadrant quadrant) {
    auto config = GetQuadrantCombatConfig(quadrant);
    if (!config) return 0;
    return config->normalWave.count + config->eliteWave.count;
}

bool IsQuadrantBossZone(ActiveQuadrant quadrant) {
    auto config = GetQuadrantCombatConfig(quadrant);
    return config ? config->isBossZone : false;
}

void PrintQuadrantCombatInfo(ActiveQuadrant quadrant) {
    auto config = GetQuadrantCombatConfig(quadrant);
    if (!config) {
        printf("⚠️ 未找到象限 %d 的配置\n", static_cast<int>(quadrant));
        return;
    }

    printf("\n========== 象限战斗配置 ==========\n");
    printf("名称: %s\n", config->name.c_str());
    printf("描述: %s\n", config->description.c_str());
    printf("难度: %d\n", config->difficultyLevel);
    printf("==================================\n\n");
}
