// AreaConfig.h
#pragma once
#include "Enemy\EnemyConfig.h"
#include <vector>

// ========== Area Types ==========
enum class AreaType {
    COMBAT,     // Combat area
    ELITE,      // Elite area
    BOSS,       // Boss area
    SHOP        // Shop area
};

// ========== Active Quadrant Enum ==========
enum class ActiveQuadrant {
    NONE = -1,
    NORTHWEST = 0,    // Northwest zone
    NORTHEAST = 1,    // Northeast zone
    SOUTHWEST = 2,    // Southwest zone
    SOUTHEAST = 3,    // Southeast zone
    ALL = 4
};

// ========== Simple Config Structure (Compatibility) ==========
struct AreaConfig {
    AreaType type;
    int difficulty;
};

// ========== Quadrant Static Deployment Config ==========
/// Quadrant configuration for static spawn system
struct QuadrantStaticConfig {
    ActiveQuadrant quadrant;                  // Quadrant ID
    AreaType areaType;                        // Area type
    int difficulty;                           // Difficulty level (1-5)
    const char* name;                         // Name
    const char* description;                  // Description
    std::vector<EnemySpawnConfig> enemies;    // Enemy list (static deployment)

    // State
    bool isCleared;                           // Is cleared

    QuadrantStaticConfig()
        : quadrant(ActiveQuadrant::NONE)
        , areaType(AreaType::COMBAT)
        , difficulty(1)
        , name("")
        , description("")
        , isCleared(false)
    {
    }
};

/// Get quadrant name
inline const char* GetQuadrantName(ActiveQuadrant quadrant) {
    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST: return "Northwest";
    case ActiveQuadrant::NORTHEAST: return "Northeast";
    case ActiveQuadrant::SOUTHWEST: return "Southwest";
    case ActiveQuadrant::SOUTHEAST: return "Southeast";
    case ActiveQuadrant::ALL:       return "All Areas";
    default:                        return "None";
    }
}

/// Get quadrant description
inline const char* GetQuadrantDescription(ActiveQuadrant quadrant) {
    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST: return "Tutorial Zone";
    case ActiveQuadrant::NORTHEAST: return "Advanced Zone";
    case ActiveQuadrant::SOUTHWEST: return "Challenge Zone";
    case ActiveQuadrant::SOUTHEAST: return "Boss Zone";
    default:                        return "";
    }
}

/// Get area type name
inline const char* GetAreaTypeName(AreaType type) {
    switch (type) {
    case AreaType::COMBAT:  return "Combat Area";
    case AreaType::ELITE:   return "Elite Area";
    case AreaType::BOSS:    return "Boss Area";
    case AreaType::SHOP:    return "Shop Area";
    default:                return "Unknown";
    }
}

/// Get quadrant index (for array access)
inline int GetQuadrantIndex(ActiveQuadrant quadrant) {
    return static_cast<int>(quadrant);
}