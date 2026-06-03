// ========== CombatController.h ==========
// Combat Flow Controller - Manages quadrant-based combat progression
// Handles enemy waves, phase transitions, and victory conditions

#pragma once

#include "FrameWork\vector3.h"
#include "CombatConfig.h"
#include <vector>

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Forward Declarations
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

class Enemy;
enum class ActiveQuadrant;
enum class EnemyVariant;

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Combat Phase Enumeration
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

enum class CombatPhase {
    INACTIVE,           // Not active
    NORMAL_WAVE,        // Normal enemy wave
    PHASE_TRANSITION,   // Phase transition (delayed)
    ELITE_WAVE,         // Elite enemy wave
    BOSS_FIGHT,         // Boss battle
    COMPLETED           // Completed
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Spawn Request Structure
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

/// Request for spawning an enemy with delay
struct SpawnRequest {
    EnemyVariant type;         // Enemy type to spawn
    Vector3 position;          // Spawn position
    float spawnDelay;          // Spawn delay (seconds)
    float remainingTime;       // Remaining time until spawn
    bool isElite;              // Is elite enemy

    SpawnRequest(EnemyVariant t, const Vector3& pos, float delay, bool elite = false)
        : type(t), position(pos), spawnDelay(delay), remainingTime(delay), isElite(elite) {
    }
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Combat Statistics Data
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

/// Tracks combat statistics for current quadrant
struct CombatStats {
    int normalEnemiesSpawned;   // Normal enemies spawned
    int normalEnemiesKilled;    // Normal enemies killed
    int eliteEnemiesSpawned;    // Elite enemies spawned
    int eliteEnemiesKilled;     // Elite enemies killed
    int totalEnemiesSpawned;    // Total enemies spawned
    int totalEnemiesKilled;     // Total enemies killed
    float combatDuration;       // Combat duration (seconds)

    void Reset() {
        normalEnemiesSpawned = 0;
        normalEnemiesKilled = 0;
        eliteEnemiesSpawned = 0;
        eliteEnemiesKilled = 0;
        totalEnemiesSpawned = 0;
        totalEnemiesKilled = 0;
        combatDuration = 0.0f;
    }
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// CombatController Class
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

/// Combat Flow Controller
/// 
/// Responsibilities:
/// - Manage quadrant combat flow
/// - Track enemy spawning and kills
/// - Control combat phase transitions
/// - Trigger victory conditions
class CombatController {
private:
    static CombatController* s_Instance;

    // ========== Current Combat State ==========
    ActiveQuadrant m_CurrentQuadrant;           // Active quadrant
    CombatPhase m_CurrentPhase;                 // Current combat phase
    const QuadrantCombatConfig* m_CurrentConfig; // Active combat configuration

    // ========== Kill Tracking ==========
    int m_NormalEnemiesKilled;                  // Normal enemies killed
    int m_EliteEnemiesKilled;                   // Elite enemies killed

    // ========== Enemy Management ==========
    std::vector<SpawnRequest> m_SpawnQueue;     // Pending spawn requests

    // ========== Combat Statistics ==========
    CombatStats m_Stats;                        // Combat statistics
    float m_PhaseTransitionTimer;               // Phase transition timer

    // ========== Constructor & Destructor ==========
    CombatController();
    ~CombatController();

    // ========== Internal Methods ==========

    // Enemy Spawning
    void QueueNormalWave();                                      // Queue normal enemy wave
    void QueueEliteWave();                                       // Queue elite enemy wave
    void ProcessSpawnQueue(float deltaTime);                     // Process spawn queue
    Enemy* SpawnEnemyImmediate(const SpawnRequest& request);     // Spawn enemy immediately

    // Position Generation
    Vector3 GetRandomSpawnPosition() const;                      // Get random spawn position
    Vector3 GetQuadrantSpawnPosition() const;                    // Get quadrant spawn position

    // Enemy Creation
    Enemy* CreateEnemyByType(EnemyVariant type, const Vector3& position);  // Create enemy by type
    void ConfigureEnemy(Enemy* enemy, const SpawnRequest& request);        // Configure enemy

    // Phase Control
    void CheckPhaseCompletion();                                 // Check if phase is complete
    void AdvancePhase();                                         // Advance to next phase
    void OnNormalWaveComplete();                                 // Normal wave completed callback
    void OnEliteWaveComplete();                                  // Elite wave completed callback
    void OnBossFightComplete();                                  // Boss fight completed callback

    // Victory Handling
    void HandleQuadrantVictory();                                // Handle quadrant victory
    void OpenNextQuadrantWalls();                                // Open walls to next quadrant
    void TriggerVictoryCinematic();                              // Trigger victory cinematic

public:
    // ========== Singleton Pattern ==========
    static CombatController* GetInstance();
    static void DestroyInstance();

    // ========== Main Interface ==========

    /// Activate quadrant combat
    /// @param quadrant Quadrant to activate
    void ActivateQuadrant(ActiveQuadrant quadrant);

    /// Update combat logic (called every frame)
    /// @param deltaTime Frame delta time
    void Update(float deltaTime);

    /// Deactivate current combat
    void DeactivateCombat();

    // ========== Enemy Management ==========

    /// Enemy killed callback
    /// @param enemy Killed enemy
    void OnEnemyKilled(Enemy* enemy);

    /// Clear all enemies
    void ClearAllEnemies();

    // ========== State Queries ==========

    /// Get current combat phase
    CombatPhase GetCurrentPhase() const { return m_CurrentPhase; }

    /// Get current quadrant
    ActiveQuadrant GetCurrentQuadrant() const { return m_CurrentQuadrant; }

    /// Is combat active
    bool IsActive() const { return m_CurrentPhase != CombatPhase::INACTIVE; }

    /// Is combat completed
    bool IsCompleted() const { return m_CurrentPhase == CombatPhase::COMPLETED; }

    /// Get active enemy count
    int GetActiveEnemyCount() const;

    /// Get normal enemy kill count
    int GetNormalKills() const { return m_NormalEnemiesKilled; }

    /// Get elite enemy kill count
    int GetEliteKills() const { return m_EliteEnemiesKilled; }

    /// Get remaining normal enemy count
    int GetRemainingNormalEnemies() const;

    /// Get remaining elite enemy count
    int GetRemainingEliteEnemies() const;

    /// Get combat statistics
    const CombatStats& GetStats() const { return m_Stats; }

    // ========== Debug Methods ==========

    /// Print current combat status
    void PrintStatus() const;

    /// Print combat statistics
    void PrintStats() const;

    /// Skip current phase (debug only)
    void SkipCurrentPhase();

    /// Force complete quadrant (debug only)
    void ForceCompleteQuadrant();
};

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Helper Functions
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

/// Get combat phase name
/// @param phase Combat phase
/// @return Phase name string
inline const char* GetCombatPhaseName(CombatPhase phase) {
    switch (phase) {
    case CombatPhase::INACTIVE:         return "Inactive";
    case CombatPhase::NORMAL_WAVE:      return "Normal Wave";
    case CombatPhase::PHASE_TRANSITION: return "Phase Transition";
    case CombatPhase::ELITE_WAVE:       return "Elite Wave";
    case CombatPhase::BOSS_FIGHT:       return "Boss Fight";
    case CombatPhase::COMPLETED:        return "Completed";
    default:                            return "Unknown";
    }
}