// EnemyConfig.h - Enemy Core Configuration
// Purpose: Define enemy types, categories, AI behaviors, and basic structures
#pragma once
#include "FrameWork\main.h"
#include "FrameWork\vector3.h"

// ========== AI Behavior Types ==========
enum class AIBehavior {
    CHASE_PLAYER,   // Chase player
    ZONE_GUARD,     // Zone guard
    PATROL,         // Patrol
    BOSS            // Boss AI
};

// ========== Enemy Variant Types ==========
/// Defines all specific enemy types
enum class EnemyVariant {
    SOLDIER_A = 0,        // Normal Soldier A - Index 0
    SOLDIER_B = 1,        // Heavy Soldier B - Index 1
    SOLDIER_C = 2,        // Elite Soldier C - Index 2
    ELITE_MUTANT = 3,     // Elite - Mutant - Index 3
    ELITE_ASSASSIN = 4,   // Elite - Assassin - Index 4
    BOSS_TITAN = 5,       // Boss - Titan - Index 5
    COUNT = 6
};

// ========== Enemy Category ==========
/// Used to quickly distinguish enemy levels
enum class EnemyCategory {
    NORMAL,  // Normal enemy
    ELITE,   // Elite enemy
    BOSS     // Boss
};

// ========== Patrol Types ==========
enum class PatrolType {
    NONE,        // No patrol (fixed position)
    CIRCLE,      // Circle patrol
    LINE,        // Line patrol
    RANDOM       // Random walk
};

// ========== Enemy Spawn Configuration ==========
/// Enemy configuration data for static spawn system
struct EnemySpawnConfig {
    EnemyVariant variant;        // Enemy variant type
    AIBehavior behavior;         // AI behavior
    Vector3 position;            // Spawn position
    Vector3 patrolCenter;        // Patrol center point
    float patrolRadius;          // Patrol radius
    PatrolType patrolType;       // Patrol type
    bool isGuardian;             // Is guardian

    // Default constructor
    EnemySpawnConfig()
        : variant(EnemyVariant::SOLDIER_A)
        , behavior(AIBehavior::PATROL)
        , position(0, 0, 0)
        , patrolCenter(0, 0, 0)
        , patrolRadius(5.0f)
        , patrolType(PatrolType::CIRCLE)
        , isGuardian(false)
    {
    }

    // Convenience constructor
    EnemySpawnConfig(EnemyVariant v, Vector3 pos, float radius = 5.0f,
        PatrolType patrol = PatrolType::CIRCLE, bool guardian = false)
        : variant(v)
        , behavior(AIBehavior::PATROL)
        , position(pos)
        , patrolCenter(pos)
        , patrolRadius(radius)
        , patrolType(patrol)
        , isGuardian(guardian)
    {
    }
};

// ========== Helper Functions ==========

/// Get enemy category from variant
/// @param variant Enemy variant
/// @return Enemy category
inline EnemyCategory GetEnemyCategoryFromVariant(EnemyVariant variant) {
    switch (variant) {
    case EnemyVariant::SOLDIER_A:
    case EnemyVariant::SOLDIER_B:
    case EnemyVariant::SOLDIER_C:
        return EnemyCategory::NORMAL;

    case EnemyVariant::ELITE_MUTANT:
    case EnemyVariant::ELITE_ASSASSIN:
        return EnemyCategory::ELITE;

    case EnemyVariant::BOSS_TITAN:
        return EnemyCategory::BOSS;

    default:
        return EnemyCategory::NORMAL;
    }
}

/// Check if enemy is elite or boss
/// @param variant Enemy variant
/// @return True if elite or boss
inline bool IsEliteOrBoss(EnemyVariant variant) {
    EnemyCategory category = GetEnemyCategoryFromVariant(variant);
    return category == EnemyCategory::ELITE || category == EnemyCategory::BOSS;
}

/// Get enemy variant name
inline const char* GetEnemyVariantName(EnemyVariant variant) {
    switch (variant) {
    case EnemyVariant::SOLDIER_A:       return "Soldier A";
    case EnemyVariant::SOLDIER_B:       return "Heavy Soldier B";
    case EnemyVariant::SOLDIER_C:       return "Elite Soldier C";
    case EnemyVariant::ELITE_MUTANT:    return "Elite Mutant";
    case EnemyVariant::ELITE_ASSASSIN:  return "Elite Assassin";
    case EnemyVariant::BOSS_TITAN:      return "Boss Titan";
    default:                            return "Unknown";
    }
}

/// Get patrol type name
inline const char* GetPatrolTypeName(PatrolType type) {
    switch (type) {
    case PatrolType::NONE:      return "Fixed Guard";
    case PatrolType::CIRCLE:    return "Circle Patrol";
    case PatrolType::LINE:      return "Line Patrol";
    case PatrolType::RANDOM:    return "Random Walk";
    default:                    return "Unknown";
    }
}

/// Get AI behavior name
inline const char* GetAIBehaviorName(AIBehavior behavior) {
    switch (behavior) {
    case AIBehavior::CHASE_PLAYER:  return "Chase Player";
    case AIBehavior::ZONE_GUARD:    return "Zone Guard";
    case AIBehavior::PATROL:        return "Patrol";
    case AIBehavior::BOSS:          return "Boss AI";
    default:                        return "Unknown";
    }
}