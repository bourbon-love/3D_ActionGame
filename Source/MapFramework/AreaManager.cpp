// ========== AreaManager.cpp ==========
// Area management system - Handles quadrant-based combat zones, walls, and progression
// Implements intelligent plain positioning system for terrain-based areas

#include "MapFramework\AreaManager.h"
#include "MapFramework\AreaWall.h"
#include "MapFramework\Terrain.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <cmath>
#include "Enemy\EnemyManager.h"
#include "FrameWork\camera.h"

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Singleton Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

AreaManager* AreaManager::s_Instance = nullptr;

AreaManager* AreaManager::GetInstance() {
    if (!s_Instance) {
        s_Instance = new AreaManager();
    }
    return s_Instance;
}

void AreaManager::DestroyInstance() {
    delete s_Instance;
    s_Instance = nullptr;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

AreaManager::AreaManager() {
    m_HasActiveArea = false;
    m_WallBetween_NW_NE = nullptr;
    m_WallBetween_NW_SW = nullptr;
    m_WallBetween_NE_SE = nullptr;
    m_WallBetween_SW_SE = nullptr;
    m_ActiveQuadrant = ActiveQuadrant::NONE;
}

AreaManager::~AreaManager() {
    // AreaWall objects are automatically managed by Scene
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Area Initialization
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::InitializeAreas() {
    // Get terrain from scene
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    if (!terrain) {
        // Fallback to default area if no terrain found
        SetupMainArea(Vector3(0.0f, 0.0f, 0.0f), 500.0f, "Default Arena");
        return;
    }

    // Calculate area based on terrain dimensions
    Vector3 center = terrain->GetTerrainWorldCenter();
    float radius = terrain->GetTerrainRadius() * 0.95f;  // 95% of terrain radius

    SetupMainArea(center, radius, "Battle Arena");
}

void AreaManager::SetupMainArea(const Vector3& center, float radius, const std::string& name) {
    m_MainArea.center = center;
    m_MainArea.radius = radius;
    m_MainArea.areaName = name;
    m_HasActiveArea = true;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Wall Creation & Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::CreateFourWalls() {
    if (!m_HasActiveArea) {
        return;
    }

    Vector3 center = m_MainArea.center;
    float radius = m_MainArea.radius;

    // Calculate wall height based on area size
    float wallHeight = 50.0f;
    if (radius > 500.0f) {
        wallHeight = 80.0f;
    }
    else if (radius > 300.0f) {
        wallHeight = 60.0f;
    }

    Scene* scene = Manager::GetScene();
    if (!scene) {
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Wall A: Northwest ↔ Northeast (North wall, west half)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_WallBetween_NW_NE = scene->AddGameObject<AreaWall>(1);

    Vector3 wallA_start(center.x - radius * 0.5f, center.y, center.z + radius * 0.5f);
    Vector3 wallA_end(center.x + radius * 0.5f, center.y, center.z + radius * 0.5f);

    m_WallBetween_NW_NE->InitWall(wallA_start, wallA_end, wallHeight);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Wall B: Northwest ↔ Southwest (West wall)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_WallBetween_NW_SW = scene->AddGameObject<AreaWall>(1);

    Vector3 wallB_start(center.x - radius * 0.5f, center.y, center.z - radius * 0.5f);
    Vector3 wallB_end(center.x - radius * 0.5f, center.y, center.z + radius * 0.5f);

    m_WallBetween_NW_SW->InitWall(wallB_start, wallB_end, wallHeight);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Wall C: Northeast ↔ Southeast (East wall)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_WallBetween_NE_SE = scene->AddGameObject<AreaWall>(1);

    Vector3 wallC_start(center.x + radius * 0.5f, center.y, center.z - radius * 0.5f);
    Vector3 wallC_end(center.x + radius * 0.5f, center.y, center.z + radius * 0.5f);

    m_WallBetween_NE_SE->InitWall(wallC_start, wallC_end, wallHeight);

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Wall D: Southwest ↔ Southeast (South wall)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    m_WallBetween_SW_SE = scene->AddGameObject<AreaWall>(1);

    Vector3 wallD_start(center.x - radius * 0.5f, center.y, center.z - radius * 0.5f);
    Vector3 wallD_end(center.x + radius * 0.5f, center.y, center.z - radius * 0.5f);

    m_WallBetween_SW_SE->InitWall(wallD_start, wallD_end, wallHeight);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Individual Wall Control
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::OpenWall_NW_NE() {
    if (m_WallBetween_NW_NE) {
        m_WallBetween_NW_NE->Open();
    }
}

void AreaManager::OpenWall_NW_SW() {
    if (m_WallBetween_NW_SW) {
        m_WallBetween_NW_SW->Open();
    }
}

void AreaManager::OpenWall_NE_SE() {
    if (m_WallBetween_NE_SE) {
        m_WallBetween_NE_SE->Open();
    }
}

void AreaManager::OpenWall_SW_SE() {
    if (m_WallBetween_SW_SE) {
        m_WallBetween_SW_SE->Open();
    }
}

void AreaManager::CloseAllWalls() {
    if (m_WallBetween_NW_NE) m_WallBetween_NW_NE->Close();
    if (m_WallBetween_NW_SW) m_WallBetween_NW_SW->Close();
    if (m_WallBetween_NE_SE) m_WallBetween_NE_SE->Close();
    if (m_WallBetween_SW_SE) m_WallBetween_SW_SE->Close();
}

void AreaManager::OpenAllWalls() {
    OpenWall_NW_NE();
    OpenWall_NW_SW();
    OpenWall_NE_SE();
    OpenWall_SW_SE();
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Wall Position Getters
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

Vector3 AreaManager::GetWallPosition_NW_NE() const {
    Vector3 center = m_MainArea.center;
    return Vector3(center.x, center.y + 25.0f, center.z + m_MainArea.radius * 0.5f);
}

Vector3 AreaManager::GetWallPosition_NW_SW() const {
    Vector3 center = m_MainArea.center;
    return Vector3(center.x - m_MainArea.radius * 0.5f, center.y + 25.0f, center.z);
}

Vector3 AreaManager::GetWallPosition_NE_SE() const {
    Vector3 center = m_MainArea.center;
    return Vector3(center.x + m_MainArea.radius * 0.5f, center.y + 25.0f, center.z);
}

Vector3 AreaManager::GetWallPosition_SW_SE() const {
    Vector3 center = m_MainArea.center;
    return Vector3(center.x, center.y + 25.0f, center.z - m_MainArea.radius * 0.5f);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Active Quadrant Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::SetActiveQuadrant(ActiveQuadrant quadrant) {
    m_ActiveQuadrant = quadrant;

    // Debug output for active quadrant
    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST:
        printf("[AreaManager] Active area: Northwest (Area 1)\n");
        break;
    case ActiveQuadrant::NORTHEAST:
        printf("[AreaManager] Active area: Northeast (Area 2)\n");
        break;
    case ActiveQuadrant::SOUTHWEST:
        printf("[AreaManager] Active area: Southwest (Area 3)\n");
        break;
    case ActiveQuadrant::SOUTHEAST:
        printf("[AreaManager] Active area: Southeast (Area 4)\n");
        break;
    case ActiveQuadrant::ALL:
        printf("[AreaManager] Active area: All quadrants\n");
        break;
    default:
        break;
    }
}

bool AreaManager::IsPositionInActiveQuadrant(const Vector3& position) const {
    // If all quadrants are open, any position is valid
    if (m_ActiveQuadrant == ActiveQuadrant::ALL) {
        return true;
    }

    // If no active quadrant, no position is valid
    if (m_ActiveQuadrant == ActiveQuadrant::NONE) {
        return false;
    }

    // Get quadrant of the position
    TerrainQuadrant currentQuad = GetQuadrant(position);

    // Check if position matches active quadrant
    switch (m_ActiveQuadrant) {
    case ActiveQuadrant::NORTHWEST:
        return currentQuad == TerrainQuadrant::NORTHWEST;

    case ActiveQuadrant::NORTHEAST:
        return currentQuad == TerrainQuadrant::NORTHEAST;

    case ActiveQuadrant::SOUTHWEST:
        return currentQuad == TerrainQuadrant::SOUTHWEST;

    case ActiveQuadrant::SOUTHEAST:
        return currentQuad == TerrainQuadrant::SOUTHEAST;

    default:
        return false;
    }
}

Vector3 AreaManager::GetQuadrantCenter(ActiveQuadrant quadrant) const {
    Vector3 center = m_MainArea.center;
    float offset = m_MainArea.radius * 0.3f;  // Quadrant center offset

    Vector3 quadrantCenter = center;

    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST:
        quadrantCenter.x -= offset;
        quadrantCenter.z += offset;
        break;

    case ActiveQuadrant::NORTHEAST:
        quadrantCenter.x += offset;
        quadrantCenter.z += offset;
        break;

    case ActiveQuadrant::SOUTHWEST:
        quadrantCenter.x -= offset;
        quadrantCenter.z -= offset;
        break;

    case ActiveQuadrant::SOUTHEAST:
        quadrantCenter.x += offset;
        quadrantCenter.z -= offset;
        break;

    case ActiveQuadrant::ALL:
    case ActiveQuadrant::NONE:
    default:
        // Use center of entire area
        quadrantCenter = center;
        break;
    }

    return quadrantCenter;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Collision Detection
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

bool AreaManager::IsPositionBlockedByCrossWalls(const Vector3& position) const {
    // Check collision with each wall
    if (m_WallBetween_NW_NE && m_WallBetween_NW_NE->IsBlocking(position)) return true;
    if (m_WallBetween_NW_SW && m_WallBetween_NW_SW->IsBlocking(position)) return true;
    if (m_WallBetween_NE_SE && m_WallBetween_NE_SE->IsBlocking(position)) return true;
    if (m_WallBetween_SW_SE && m_WallBetween_SW_SE->IsBlocking(position)) return true;
    return false;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Quadrant Detection
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

AreaManager::TerrainQuadrant AreaManager::GetQuadrant(const Vector3& position) const {
    Vector3 center = m_MainArea.center;

    // Determine position relative to center
    bool isNorth = position.z >= center.z;
    bool isWest = position.x <= center.x;

    // Return corresponding quadrant
    if (isNorth && isWest) {
        return TerrainQuadrant::NORTHWEST;
    }
    else if (isNorth && !isWest) {
        return TerrainQuadrant::NORTHEAST;
    }
    else if (!isNorth && isWest) {
        return TerrainQuadrant::SOUTHWEST;
    }
    else {
        return TerrainQuadrant::SOUTHEAST;
    }
}

const char* AreaManager::GetQuadrantName(const Vector3& position) const {
    static const char* names[] = {
        "Northwest (NW)",
        "Northeast (NE)",
        "Southwest (SW)",
        "Southeast (SE)"
    };
    return names[(int)GetQuadrant(position)];
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Utility Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

float AreaManager::CalculateDistance2D(const Vector3& pos1, const Vector3& pos2) {
    float dx = pos1.x - pos2.x;
    float dz = pos1.z - pos2.z;
    return sqrtf(dx * dx + dz * dz);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Quadrant Configuration
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::InitQuadrants() {
    // Configure all 4 quadrants with enemies
    ConfigureNorthWest();
    ConfigureNorthEast();
    ConfigureSouthWest();
    ConfigureSouthEast();
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Northwest Quadrant Configuration (Tutorial Zone)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::ConfigureNorthWest() {
    QuadrantStaticConfig& config = m_QuadrantConfigs[0];
    config.quadrant = ActiveQuadrant::NORTHWEST;
    config.areaType = AreaType::COMBAT;
    config.difficulty = 1;
    config.name = "Northwest Tutorial Zone";
    config.description = "Learn combat system";
    config.isCleared = false;

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Enemy 1: Fixed Guard - Stationary
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    {
        Vector3 pos = Vector3(-102.17f, 6.73f, 110.04f);

        EnemySpawnConfig enemy1;
        enemy1.variant = EnemyVariant::SOLDIER_A;
        enemy1.behavior = AIBehavior::ZONE_GUARD;  // Guard AI
        enemy1.position = pos;
        enemy1.patrolCenter = pos;
        enemy1.patrolRadius = 0.0f;
        enemy1.patrolType = PatrolType::NONE;
        enemy1.isGuardian = false;

        config.enemies.push_back(enemy1);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Enemy 2: Circle Patrol
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    {
        Vector3 pos = Vector3(-140.69f, 4.61f, 78.66f);

        EnemySpawnConfig enemy2;
        enemy2.variant = EnemyVariant::SOLDIER_A;
        enemy2.behavior = AIBehavior::PATROL;     // Patrol AI
        enemy2.position = pos;
        enemy2.patrolCenter = pos;                // Center at spawn point
        enemy2.patrolRadius = 8.0f;               // 8 meter radius
        enemy2.patrolType = PatrolType::CIRCLE;   // Circle patrol
        enemy2.isGuardian = false;

        config.enemies.push_back(enemy2);
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // Enemy 3: Line Patrol Guardian
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    {
        Vector3 pos = Vector3(-160.27f, 6.57f, 24.58f);

        EnemySpawnConfig enemy3;
        enemy3.variant = EnemyVariant::SOLDIER_B;
        enemy3.behavior = AIBehavior::PATROL;     // Patrol AI
        enemy3.position = pos;
        enemy3.patrolCenter = pos;                // Center at spawn point
        enemy3.patrolRadius = 6.0f;               // 6 meter line patrol
        enemy3.patrolType = PatrolType::LINE;     // Line patrol
        enemy3.isGuardian = true;                 // Guardian flag (must defeat to progress)

        config.enemies.push_back(enemy3);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Northeast Quadrant Configuration (Practice Zone)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::ConfigureNorthEast() {
    QuadrantStaticConfig& config = m_QuadrantConfigs[1];
    config.quadrant = ActiveQuadrant::NORTHEAST;
    config.areaType = AreaType::COMBAT;
    config.difficulty = 2;
    config.name = "Northeast Practice Zone";
    config.description = "Improve combat skills";
    config.isCleared = false;

    // Elite Assassin
    {
        //Vector3 pos = Vector3(-145.03f, 6.46f, -29.62f);
        Vector3 pos = Vector3(-145.03f, 4.46f, -29.62f);

        EnemySpawnConfig enemy1;
        enemy1.variant = EnemyVariant::ELITE_ASSASSIN;
        enemy1.behavior = AIBehavior::ZONE_GUARD;
        enemy1.position = pos;
        enemy1.patrolCenter = pos;
        enemy1.patrolRadius = 0.0f;
        enemy1.patrolType = PatrolType::NONE;
        enemy1.isGuardian = false;

        config.enemies.push_back(enemy1);
    }

    // Elite Mutant Guardian
    {
        Vector3 pos = Vector3(-41.92f, 2.70f, -90.95f);

        EnemySpawnConfig enemy2;
        enemy2.variant = EnemyVariant::ELITE_ASSASSIN;
        enemy2.behavior = AIBehavior::ZONE_GUARD;
        enemy2.position = pos;
        enemy2.patrolCenter = pos;
        enemy2.patrolRadius = 0.0f;
        enemy2.patrolType = PatrolType::NONE;
        enemy2.isGuardian = true;  // Guardian

        config.enemies.push_back(enemy2);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Southwest Quadrant Configuration (Challenge Zone)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::ConfigureSouthWest() {
    QuadrantStaticConfig& config = m_QuadrantConfigs[2];
    config.quadrant = ActiveQuadrant::SOUTHWEST;
    config.areaType = AreaType::COMBAT;
    config.difficulty = 3;
    config.name = "Southwest Challenge Zone";
    config.description = "Comprehensive combat test";
    config.isCleared = false;

    // Elite Assassin
    {
        Vector3 pos = Vector3(35.95f, 2.04f, -144.88f);

        EnemySpawnConfig enemy1;
        enemy1.variant = EnemyVariant::ELITE_MUTANT;
        enemy1.behavior = AIBehavior::ZONE_GUARD;
        enemy1.position = pos;
        enemy1.patrolCenter = pos;
        enemy1.patrolRadius = 0.0f;
        enemy1.patrolType = PatrolType::NONE;
        enemy1.isGuardian = false;

        config.enemies.push_back(enemy1);
    }

    // Elite Mutant Guardian
    {
        Vector3 pos = Vector3(145.57f, 2.02f, -164.60f);

        EnemySpawnConfig enemy2;
        enemy2.variant = EnemyVariant::ELITE_MUTANT;
        enemy2.behavior = AIBehavior::ZONE_GUARD;
        enemy2.position = pos;
        enemy2.patrolCenter = pos;
        enemy2.patrolRadius = 0.0f;
        enemy2.patrolType = PatrolType::NONE;
        enemy2.isGuardian = true;  // Guardian

        config.enemies.push_back(enemy2);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Southeast Quadrant Configuration (Boss Zone)
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::ConfigureSouthEast() {
    QuadrantStaticConfig& config = m_QuadrantConfigs[3];
    config.quadrant = ActiveQuadrant::SOUTHEAST;
    config.areaType = AreaType::BOSS;
    config.difficulty = 4;
    config.name = "Southeast Boss Zone";
    config.description = "Final challenge";
    config.isCleared = false;

    // Boss Titan
    {
        Vector3 pos = Vector3(163.95f, 4.26f, -47.45f);

        EnemySpawnConfig boss;
        boss.variant = EnemyVariant::BOSS_TITAN;
        boss.behavior = AIBehavior::ZONE_GUARD;
        boss.position = pos;
        boss.patrolCenter = pos;
        boss.patrolRadius = 0.0f;
        boss.patrolType = PatrolType::NONE;
        boss.isGuardian = true;

        config.enemies.push_back(boss);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Enemy Spawning
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::SpawnQuadrantEnemies(ActiveQuadrant quadrant) {
    int index = GetQuadrantIndex(quadrant);
    if (index < 0 || index >= 4) {
        printf("[AreaManager] ERROR: Invalid quadrant index %d\n", index);
        return;
    }

    QuadrantStaticConfig& config = m_QuadrantConfigs[index];

    // Delegate enemy spawning to EnemyManager
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        enemyManager->SpawnEnemiesFromConfig(&config);
    }
    else {
        printf("[AreaManager] ERROR: Cannot get EnemyManager instance\n");
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Quadrant Completion Checking
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

bool AreaManager::IsCurrentQuadrantCleared() {
    // No valid quadrant selected
    if (m_ActiveQuadrant == ActiveQuadrant::NONE ||
        m_ActiveQuadrant == ActiveQuadrant::ALL) {
        return false;
    }

    int index = GetQuadrantIndex(m_ActiveQuadrant);
    if (index < 0 || index >= 4) {
        printf("[AreaManager] IsCurrentQuadrantCleared - Invalid index: %d\n", index);
        return false;
    }

    QuadrantStaticConfig& config = m_QuadrantConfigs[index];

    // Check if already marked as cleared
    if (config.isCleared) {
        printf("[AreaManager] Quadrant already marked as completed\n");
        return true;
    }

    // Check if all guardians defeated
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    if (enemyManager) {
        bool result = enemyManager->AreAllGuardiansDefeated(&config);
        return result;
    }

    return false;
}

void AreaManager::OnQuadrantCleared(ActiveQuadrant quadrant) {
    int index = GetQuadrantIndex(quadrant);
    if (index < 0 || index >= 4) return;

    QuadrantStaticConfig& config = m_QuadrantConfigs[index];
    if (config.isCleared) return;  // Already cleared

    // Mark as cleared
    config.isCleared = true;

    if (config.areaType == AreaType::BOSS) {
        printf("[AreaManager] Boss area cleared! Game will end soon...\n");
        return;  
    }

    // Open corresponding wall based on progression path
    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST:
        // Northwest → Southwest path
        OpenWall_NW_SW();
        break;

    case ActiveQuadrant::NORTHEAST:
        // Northeast → Southwest path
        OpenWall_SW_SE();
        break;

    case ActiveQuadrant::SOUTHWEST:
        // Southwest → Southeast path
        OpenWall_NE_SE();
        break;

    case ActiveQuadrant::SOUTHEAST:
        // Final boss defeated - open final wall
        OpenWall_NW_NE();
        break;

    default:
        break;
    }

    // Trigger victory camera cinematic
    TriggerVictoryCinematic(quadrant);
}

const QuadrantStaticConfig* AreaManager::GetQuadrantConfig(ActiveQuadrant quadrant) const {
    int index = GetQuadrantIndex(quadrant);
    if (index < 0 || index >= 4) return nullptr;
    return &m_QuadrantConfigs[index];
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Victory Cinematic
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void AreaManager::TriggerVictoryCinematic(ActiveQuadrant quadrant) {
    Scene* scene = Manager::GetScene();
    Camera* camera = scene ? scene->GetGameObject<Camera>() : nullptr;
    if (!camera) return;

    // Default camera position
    Vector3 cameraPos = Vector3(-102.17f, 6.73f, 110.04f);
    Vector3 wallPos;
    bool hasCinematic = false;

    // Determine which wall to focus on
    switch (quadrant) {
    case ActiveQuadrant::NORTHWEST:
        wallPos = GetWallPosition_NW_SW();
        hasCinematic = true;
        break;

    case ActiveQuadrant::NORTHEAST:
        wallPos = GetWallPosition_SW_SE();
        hasCinematic = true;
        break;

    case ActiveQuadrant::SOUTHWEST:
        wallPos = GetWallPosition_NE_SE();
        hasCinematic = true;
        break;

    case ActiveQuadrant::SOUTHEAST:
        // Final boss - focus on arena center
        wallPos = GetMainArea()->center;
        wallPos.y += 25.0f;
        hasCinematic = true;
        break;

    default:
        break;
    }

    // Trigger camera focus if cinematic is enabled
    if (hasCinematic) {
        camera->FocusOnTarget(wallPos, cameraPos);
    }
}