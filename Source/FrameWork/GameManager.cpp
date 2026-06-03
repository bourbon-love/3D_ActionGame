// ========== GameManager.cpp ==========
// Game manager - Handles game state, progression, and quadrant transitions
// Manages player spawning, enemy progression, and victory conditions

#include "FrameWork\GameManager.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\polygon.h"
#include "FrameWork\input.h"
#include "MapFramework\AreaConfig.h"
#include "Combat\CombatController.h"  
#include "MapFramework\AreaManager.h"
#include "FrameWork\player.h"
#include "Scene\result.h"
#include "MapFramework\Terrain.h"
#include "UI\score.h"
#include "Enemy\EnemyManager.h"
#include <Enemy/BossEnemy.h>

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

GameManager::GameManager() {
    m_GameState = GameState::INITIALIZING;
    m_TotalEnemiesKilled = 0;
    m_TotalPlayTime = 0.0f;
    m_Player = nullptr;
    m_DefaultSpawnPosition = Vector3(14.0f, 9.0f, 40.0f);
    m_ShowVictoryScreen = false;
    m_VictoryBackground = nullptr;
    m_VictoryScore = nullptr;
    m_ImmediateTransitionRequested = false;
    m_TransitionDelay = 0.0f;     
    m_TransitionTimer = 0.0f;
}

GameManager::~GameManager() {
    // Resource cleanup handled by scene
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Initialization
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::Init() {
    // 1. Initialize manager systems
    InitializeManagers();

    // 2. Create player
    CreatePlayer();

    // 3. Initialize quadrant sequence
    InitializeQuadrantSequence();

    // 4. Start first quadrant
    StartFirstQuadrant();

    m_GameState = GameState::PLAYING;
}

void GameManager::InitializeManagers() {
    // Get terrain reference
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();

    // Initialize area manager
    AreaManager* areaManager = AreaManager::GetInstance();
    areaManager->InitializeAreas();
    areaManager->InitQuadrants();

    if (terrain) {
        // Setup area based on terrain dimensions
        float terrainRadius = terrain->GetTerrainRadius();
        Vector3 terrainPosition = terrain->GetTerrainWorldCenter();

        areaManager->SetupMainArea(
            terrainPosition,
            terrainRadius * 0.95f,  // Use 95% of terrain radius
            "Open World Arena"
        );

        // Create the four walls dividing quadrants
        areaManager->CreateFourWalls();
    }
    else {
        // Fallback to default area
        areaManager->SetupMainArea(
            Vector3(0.0f, 0.0f, 0.0f),
            500.0f,
            "Default Arena"
        );
    }
}

void GameManager::CreatePlayer() {
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    AreaManager* areaManager = AreaManager::GetInstance();

    // Spawn player in scene
    m_Player = Manager::GetScene()->AddGameObject<PLAYER>(1);

    if (!terrain) {
        printf("[GameManager] WARNING: Cannot find terrain\n");
    }

    if (m_Player) {
        // Set initial spawn position
        Vector3 playerSpawn = { -56.5f, 1.0f, 118.0f };

        // Adjust Y position based on terrain height
        if (terrain) {
            playerSpawn.y = terrain->GetHeightAt(playerSpawn.x, playerSpawn.z) + 1.0f;
        }
        else {
            playerSpawn.y = 1.0f;
        }

        m_Player->SetPosition(playerSpawn);
        m_Player->SetRotation({ 0.00f, 0.00f, 0.00f });
    }
    else {
        printf("[GameManager] WARNING: Player creation failed!\n");
    }
}

ActiveQuadrant GameManager::DetermineQuadrantFromConfig(const AreaConfig& config) {
    // Map difficulty to quadrant
    switch (config.difficulty) {
    case 1: return ActiveQuadrant::NORTHWEST;  // Tutorial
    case 2: return ActiveQuadrant::NORTHEAST;  // Practice
    case 3: return ActiveQuadrant::SOUTHWEST;  // Challenge
    case 4:
    case 5: // Boss difficulty
        return ActiveQuadrant::SOUTHEAST;      // Boss
    default:
        return ActiveQuadrant::NORTHWEST;
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Update Loop
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::Update() {
    m_TotalPlayTime += Manager::GetDeltaTime();

    // Update based on current game state
    switch (m_GameState) {
    case GameState::PLAYING:
        UpdateGameplay();
        break;

    case GameState::AREA_TRANSITION:
        UpdateAreaTransition();
        break;

    case GameState::GAME_COMPLETE:
        UpdateGameComplete();
        break;

    case GameState::GAME_OVER:
        UpdateGameOver();
        break;
    }
}

void GameManager::UpdateGameplay() {
    AreaManager* areaManager = AreaManager::GetInstance();
    if (!areaManager) return;

    float deltaTime = Manager::GetDeltaTime();

    if (m_ImmediateTransitionRequested) {
        m_TransitionTimer += deltaTime;

        if (m_TransitionTimer >= m_TransitionDelay) {
            m_ImmediateTransitionRequested = false;
            m_TransitionTimer = 0.0f;

            printf("[GameManager]  Transitioning to next quadrant NOW!\n");
            TransitionToNextQuadrant();
            return;
        }

        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 1. Check if current quadrant is completed
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    static float checkTimer = 0.0f;
    static float completionTimer = 0.0f;
    static bool isWaitingForTransition = false;

    checkTimer += deltaTime;

    // Check every 1 seconds
    if (checkTimer >= 1.0f) {
        checkTimer = 0.0f;

        ActiveQuadrant currentQuadrant = areaManager->GetActiveQuadrant();
        if (currentQuadrant == ActiveQuadrant::SOUTHEAST) {
            return;
        }
        // Check if quadrant is cleared
        if (areaManager->IsCurrentQuadrantCleared()) {
            if (!isWaitingForTransition) {
                // First detection of completion
                isWaitingForTransition = true;
                completionTimer = 0.0f;

                // Immediately trigger quadrant completion callback
                areaManager->OnQuadrantCleared(areaManager->GetActiveQuadrant());
            }
        }
    }

    // Handle transition delay
    if (isWaitingForTransition) {
        completionTimer += deltaTime;

        // Transition after 1 second delay
        if (completionTimer >= 3.0f) {
            isWaitingForTransition = false;
            completionTimer = 0.0f;

            // Transition to next quadrant
            TransitionToNextQuadrant();
        }
    }

    

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 3. Debug hotkeys
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    if (Input::GetKeyTrigger('B')) {
        printf("[DEBUG] B key pressed - Teleporting to Boss Area!\n");
        DebugTeleportToBoss();
    }

    if (Input::GetKeyTrigger('K')) {
        printf("[Debug] Opening all walls\n");
        areaManager->OpenAllWalls();
    }

    if (Input::GetKeyTrigger('L')) {
        printf("[Debug] Closing all walls\n");
        areaManager->CloseAllWalls();
    }

    if (Input::GetKeyTrigger('N')) {
        printf("[Debug] Forcing transition to next area\n");
        isWaitingForTransition = false;
        TransitionToNextQuadrant();
    }

    if (Input::GetKeyTrigger('P')) {
        printf("[Debug] Printing current status\n");
        PrintCurrentStatus();
    }

    //if (Input::GetKeyTrigger(VK_F9)) {
    //    Boss::ToggleParryDebugMode();
    //}
    if (Input::GetKeyTrigger(VK_F2)) {
        Boss::ToggleParryDebugMode();
    }

}

void GameManager::UpdateAreaTransition() {
    // Transition complete, return to playing state
    m_GameState = GameState::PLAYING;
}

void GameManager::UpdateGameComplete() {
    // Wait for restart input
    /*if (Input::GetKeyTrigger('R')) {
        RestartGame();
    }*/
}

void GameManager::UpdateGameOver() {
    // Wait for restart input
    /*if (Input::GetKeyTrigger('R')) {
        RestartGame();
    }*/
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Game State Management
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::GameComplete() {
    m_GameState = GameState::GAME_COMPLETE;
}

void GameManager::GameOver() {
    m_GameState = GameState::GAME_OVER;
}

void GameManager::RestartGame() {
    // Reset game state
    m_CurrentQuadrantIndex = 0;
    m_TotalEnemiesKilled = 0;
    m_TotalPlayTime = 0.0f;

    // Reset player
    if (m_Player) {
        ResetPlayerPosition(m_DefaultSpawnPosition);
        m_Player->Heal(m_Player->GetMaxHealth());
    }

    // Restart from first quadrant
    StartFirstQuadrant();
    m_GameState = GameState::PLAYING;
}

void GameManager::ResetPlayerPosition(const Vector3& position) {
    if (!m_Player) {
        return;
    }

    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();
    Vector3 spawnPos = position;

    // Adjust Y position based on terrain
    if (terrain) {
        spawnPos.y = terrain->GetHeightAt(spawnPos.x, spawnPos.z) + 1.0f;
    }
    else {
        spawnPos.y = 1.0f;
    }

    m_Player->SetPosition(spawnPos);
}

void GameManager::SetDefaultSpawnPosition(const Vector3& position) {
    m_DefaultSpawnPosition = position;
}

void GameManager::OnEnemyKilled() {
    m_TotalEnemiesKilled++;
}

void GameManager::DebugTeleportToBoss() {
    if (!m_Player) {
        printf("[DEBUG] ERROR: Player is null!\n");
        return;
    }

    AreaManager* areaManager = AreaManager::GetInstance();
    EnemyManager* enemyManager = EnemyManager::GetInstance();
    Terrain* terrain = Manager::GetScene()->GetGameObject<Terrain>();

    if (!areaManager) {
        printf("[DEBUG] ERROR: AreaManager is null!\n");
        return;
    }

    printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("DEBUG: TELEPORTING TO BOSS AREA\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

    // ========== 1. 清除所有现有敌人 ==========
    if (enemyManager) {
        printf("[DEBUG] Clearing all existing enemies...\n");
        enemyManager->ClearAllEnemies();
    }

    // ========== 2. 打开所有墙壁 ==========
    printf("[DEBUG] Opening all walls...\n");
    areaManager->OpenAllWalls();

    // ========== 3. 重置Boss区域状态 ==========
    printf("[DEBUG] Resetting Boss area state...\n");
    const QuadrantStaticConfig* bossConfig =
        areaManager->GetQuadrantConfig(ActiveQuadrant::SOUTHEAST);

    if (bossConfig) {
        //重置cleared状态,允许重新生成
        const_cast<QuadrantStaticConfig*>(bossConfig)->isCleared = false;
    }

    // ========== 4. 设置Boss象限为活跃 ==========
    printf("[DEBUG] Setting Southeast quadrant as active...\n");
    m_CurrentQuadrantIndex = 3;
    areaManager->SetActiveQuadrant(ActiveQuadrant::SOUTHEAST);

    // ========== 5. 生成Boss ==========
    printf("[DEBUG] Spawning Boss...\n");
    areaManager->SpawnQuadrantEnemies(ActiveQuadrant::SOUTHEAST);
    
    // ========== 6. 传送玩家到Boss附近 ==========
    Vector3 bossPos = Vector3(163.95f, 4.26f, -47.45f);
    Vector3 playerSpawnPos = Vector3(
        bossPos.x,
        bossPos.y,
        bossPos.z - 25.0f
    );

    if (terrain) {
        playerSpawnPos.y = terrain->GetHeightAt(playerSpawnPos.x, playerSpawnPos.z) + 1.0f;
    }

    m_Player->SetPosition(playerSpawnPos);

    // 让玩家面向Boss
    Vector3 directionToBoss = bossPos - playerSpawnPos;
    float rotationY = atan2f(directionToBoss.x, directionToBoss.z);
    m_Player->SetRotation(Vector3(0.0f, rotationY, 0.0f));

    // ========== 7. 恢复玩家状态 ==========
    printf("[DEBUG] Restoring player health and energy...\n");
    m_Player->Heal(m_Player->GetMaxHealth());
    m_Player->RestoreEnergy(m_Player->GetMaxEnergy());

  
}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Drawing & Cleanup
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::Draw() {
    // Can draw game state UI here
}

void GameManager::Release() {
    AreaManager* areaManager = AreaManager::GetInstance();

    // Destroy area manager
    if (areaManager) {
        printf("[GameManager] Destroying AreaManager...\n");
        try {
            AreaManager::DestroyInstance();
            printf("[GameManager] AreaManager destroyed successfully\n");
        }
        catch (const std::exception& e) {
            printf("[GameManager] ERROR destroying AreaManager: %s\n", e.what());
        }
        catch (...) {
            printf("[GameManager] ERROR: Unknown exception in AreaManager destruction\n");
        }
    }
    else {
        printf("[GameManager] AreaManager is null, skipping\n");
    }

    printf("========================================\n");
    printf("GameManager::Release() - COMPLETE\n");
    printf("========================================\n\n");
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Victory Screen
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::ShowVictoryScreen() {
    if (m_ShowVictoryScreen) return;

    m_ShowVictoryScreen = true;

    // Add result UI elements to current scene
    Scene* currentScene = Manager::GetScene();
    if (currentScene) {
        // Create victory background
        m_VictoryBackground = currentScene->AddGameObject<Polygon2D>(2);
        if (m_VictoryBackground) {
            m_VictoryBackground->Init(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
                "asset\\texture\\result.png");
        }

        // Create score display
       /* m_VictoryScore = currentScene->AddGameObject<Score>(2);
        if (m_VictoryScore) {
            m_VictoryScore->SetPosition({ SCREEN_WIDTH * 0.4f, 0.0f, 0.0f });
        }*/
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Quadrant Progression System
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::InitializeQuadrantSequence() {
    m_CurrentQuadrantIndex = 0;
}

void GameManager::StartFirstQuadrant() {
    AreaManager* areaManager = AreaManager::GetInstance();

    if (areaManager) {
        // Set northwest quadrant as active (tutorial zone)
        areaManager->SetActiveQuadrant(ActiveQuadrant::NORTHWEST);

        // Spawn enemies for first quadrant
        areaManager->SpawnQuadrantEnemies(ActiveQuadrant::NORTHWEST);
    }
}

void GameManager::TransitionToNextQuadrant() {
    m_CurrentQuadrantIndex++;

    if (m_CurrentQuadrantIndex == 3) {
        AreaManager* areaManager = AreaManager::GetInstance();
        if (areaManager) {
            areaManager->SetActiveQuadrant(ActiveQuadrant::SOUTHEAST);
            areaManager->SpawnQuadrantEnemies(ActiveQuadrant::SOUTHEAST);
        }
        return;  //
    }
    // Check if all quadrants completed
    if (m_CurrentQuadrantIndex >= 4) {
        //StartFinalArea();
        return;
    }

    // Activate next quadrant
    AreaManager* areaManager = AreaManager::GetInstance();
    ActiveQuadrant nextQuadrant = (ActiveQuadrant)m_CurrentQuadrantIndex;

    if (areaManager) {
        // Set next quadrant as active
        areaManager->SetActiveQuadrant(nextQuadrant);

        // Spawn enemies for next quadrant
        areaManager->SpawnQuadrantEnemies(nextQuadrant);
    }

}

void GameManager::StartFinalArea() {
    AreaManager* areaManager = AreaManager::GetInstance();

    // Open all areas for final boss battle
    if (areaManager) {

        const QuadrantStaticConfig* bossConfig =
            areaManager->GetQuadrantConfig(ActiveQuadrant::SOUTHEAST);

        if (bossConfig && bossConfig->isCleared) {
            printf("[GameManager] Boss already defeated, skipping final area\n");
            return;
        }

        areaManager->SetActiveQuadrant(ActiveQuadrant::ALL);
        areaManager->OpenAllWalls();
        areaManager->SpawnQuadrantEnemies(ActiveQuadrant::SOUTHEAST);  // Spawn boss
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Debug & Status Display
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void GameManager::PrintCurrentStatus() const {
    AreaManager* areaManager = AreaManager::GetInstance();
    EnemyManager* enemyManager = EnemyManager::GetInstance();

    printf("\n========================================\n");
    printf("GAME STATUS\n");
    printf("========================================\n");
    printf("Current Quadrant: %d / 4\n", GetCurrentQuadrantNumber());
    printf("Game State: %d\n", (int)m_GameState);
    printf("Total Enemies Killed: %d\n", m_TotalEnemiesKilled);
    printf("Total Play Time: %.1f seconds\n", m_TotalPlayTime);

    if (enemyManager) {
        printf("\n--- Enemy Status ---\n");
        printf("  Active Enemy Count: %d\n", enemyManager->GetActiveEnemyCount());
        printf("  Alive Enemy Count: %d\n", enemyManager->GetAliveEnemyCount());
        printf("  Normal Enemy Count: %d\n", enemyManager->GetNormalEnemyCount());
        printf("  Elite Enemy Count: %d\n", enemyManager->GetEliteEnemyCount());
    }

    if (areaManager) {
        ActiveQuadrant current = areaManager->GetActiveQuadrant();
        const QuadrantStaticConfig* config = areaManager->GetQuadrantConfig(current);

        if (config) {
            printf("\n--- Current Quadrant Info ---\n");
            printf("  Name: %s\n", config->name);
            printf("  Description: %s\n", config->description);
            printf("  Difficulty: %d\n", config->difficulty);
            printf("  Cleared: %s\n", config->isCleared ? "Yes" : "No");
        }
    }

    printf("========================================\n\n");
}