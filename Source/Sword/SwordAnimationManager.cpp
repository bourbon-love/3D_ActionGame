// ========== SwordAnimationManager.cpp ==========
// Sword Animation Manager - Handles all flying sword animation sequences
// Manages attack animations including thrust, uppercut, sweep, circle sweep, and barrage

#include "SwordAnimationManager.h"
#include "FlyingSword.h"
#include "FrameWork\manager.h"
#include <cmath>

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Angle Normalization Helper Function
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

/// Normalize angle to [-PI, PI] range
Vector3 NormalizeAngleLocal(Vector3 angle) {
    angle.x = fmod(angle.x, 2 * XM_PI);
    angle.y = fmod(angle.y, 2 * XM_PI);
    angle.z = fmod(angle.z, 2 * XM_PI);

    if (angle.x > XM_PI) angle.x -= 2 * XM_PI;
    if (angle.x < -XM_PI) angle.x += 2 * XM_PI;
    if (angle.y > XM_PI) angle.y -= 2 * XM_PI;
    if (angle.y < -XM_PI) angle.y += 2 * XM_PI;
    if (angle.z > XM_PI) angle.z -= 2 * XM_PI;
    if (angle.z < -XM_PI) angle.z += 2 * XM_PI;

    return angle;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

SwordAnimationManager::SwordAnimationManager(FlyingSword* sword)
    : m_Sword(sword)
{
    // === Animation State Initialization ===
    m_IsAnimating = false;
    m_IsSpinning = false;
    m_CurrentAnimationType = SwordAnimationType::Idle;
    m_CurrentComboIndex = 0;
    m_AnimationTimer = 0.0f;
    m_AnimationDuration = 0.0f;
    m_AnimationProgress = 0.0f;

    // === Animation Parameters Initialization ===
    m_AttackDurations[0] = 0.35f;  // 1st thrust
    m_AttackDurations[1] = 0.55f;  // 2nd thrust
    m_AttackDurations[2] = 0.6f;   // 3rd uppercut
    m_AttackDurations[3] = 0.8f;   // 4th sweep
    m_AttackDurations[4] = 2.0f;   // 5th circle sweep
    m_AttackDurations[5] = 2.5f;   // 6th barrage

    m_RotationSpeed = Vector3(0.0f, 2.0f, 0.0f);
    m_BaseRotation = Vector3(0.0f, 0.0f, XM_PI / 2);
    m_AttackRotationTarget = Vector3::Zero();
    m_AttackRotationStart = Vector3::Zero();

    // === Player State Initialization ===
    m_PlayerPosition = Vector3::Zero();
    m_PlayerRotation = Vector3::Zero();

    // === Sweep Parameters Initialization ===
    m_SweepLeftPos = Vector3::Zero();
    m_SweepCenterPos = Vector3::Zero();
    m_SweepRightPos = Vector3::Zero();

    // === Circle Sweep Parameters Initialization ===
    m_CircleCenter = Vector3::Zero();
    m_CircleRadius = 4.0f;
    m_CircleStartAngle = 0.0f;

    // === Barrage Parameters Initialization ===
    m_BarrageStartPos = Vector3::Zero();
    m_BarrageDirection = Vector3::Zero();
    m_IsBarrageInitialized = false;
}

SwordAnimationManager::~SwordAnimationManager() {
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Update Loop
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::Update(float deltaTime) {
    if (!m_IsAnimating || !m_Sword) return;

    m_AnimationTimer += deltaTime;
    m_AnimationProgress = m_AnimationDuration > 0.0f ? m_AnimationTimer / m_AnimationDuration : 1.0f;

    // Update current animation based on type
    switch (m_CurrentAnimationType) {
    case SwordAnimationType::Thrust:
        UpdateThrustAnimation(m_AnimationProgress);
        break;
    case SwordAnimationType::Uppercut:
        UpdateUppercutAnimation(m_AnimationProgress);
        break;
    case SwordAnimationType::Sweep:
        UpdateSweepAnimation(m_AnimationProgress);
        break;
    case SwordAnimationType::CircleSweep:
        UpdateCircleSweepAnimation(m_AnimationProgress);
        break;
    case SwordAnimationType::Barrage:
        UpdateBarrageAnimation(m_AnimationProgress);
        break;
    }

    // Update spinning animation
    if (m_IsSpinning) {
        UpdateSpinningAnimation();
    }

    // Check if animation is complete
    if (m_AnimationProgress >= 1.0f) {
        StopAnimation();
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Animation Control
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::StartAnimation(SwordAnimationType type, int comboIndex) {
    if (!m_Sword) return;

    m_CurrentAnimationType = type;
    m_CurrentComboIndex = comboIndex;
    m_IsAnimating = true;
    m_AnimationTimer = 0.0f;
    m_AnimationProgress = 0.0f;

    // Set animation duration
    if (comboIndex >= 0 && comboIndex < 6) {
        m_AnimationDuration = m_AttackDurations[comboIndex];
    }
    else {
        m_AnimationDuration = 1.0f; // Default duration
    }

    // Initialize animation based on type
    switch (type) {
    case SwordAnimationType::Thrust:
        SetupThrustAnimation(comboIndex);
        break;
    case SwordAnimationType::Uppercut:
        SetupUppercutAnimation();
        break;
    case SwordAnimationType::Sweep:
        SetupSweepAnimation();
        break;
    case SwordAnimationType::CircleSweep:
        SetupCircleSweepAnimation();
        break;
    case SwordAnimationType::Barrage:
        SetupBarrageAnimation();
        break;
    }

    // Get combo description
    const char* attackNames[] = {
        "1st Thrust", "2nd Powerful Thrust", "3rd Uppercut",
        "4th Sweep (L→R)", "5th Circle (R→L x2)", "6th Barrage"
    };

    const char* attackName = (comboIndex >= 0 && comboIndex < 6) ?
        attackNames[comboIndex] : "Unknown";

    printf("[SwordAnim] Started %s animation: %s (%.2fs)\n",
        type == SwordAnimationType::Thrust ? "Thrust" :
        type == SwordAnimationType::Uppercut ? "Uppercut" :
        type == SwordAnimationType::Sweep ? "Sweep" :
        type == SwordAnimationType::CircleSweep ? "CircleSweep" :
        type == SwordAnimationType::Barrage ? "Barrage" : "Unknown",
        attackName, m_AnimationDuration);
}

void SwordAnimationManager::StopAnimation() {
    m_IsAnimating = false;
    m_CurrentAnimationType = SwordAnimationType::Idle;
    m_IsSpinning = false;
    m_AnimationTimer = 0.0f;
    m_AnimationProgress = 0.0f;
    m_IsBarrageInitialized = false;
}

void SwordAnimationManager::SetSpinning(bool enable, const Vector3& rotSpeed) {
    m_IsSpinning = enable;
    m_RotationSpeed = rotSpeed;
}

void SwordAnimationManager::SetAttackDurations(const float durations[6]) {
    for (int i = 0; i < 6; i++) {
        m_AttackDurations[i] = durations[i];
    }
}

void SwordAnimationManager::SetPlayerTransform(const Vector3& position, const Vector3& rotation) {
    m_PlayerPosition = position;
    m_PlayerRotation = rotation;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Animation Update Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::UpdateThrustAnimation(float progress) {
    if (!m_Sword) return;

    Vector3 playerForward = CalculatePlayerForward();

    // Adjust parameters based on combo count
    int currentAttackIndex = (m_CurrentComboIndex) % 6;
    bool isSecondThrust = (currentAttackIndex == 1);

    float backPullDistance = isSecondThrust ? -1.2f : -0.8f;
    float forwardDistance = isSecondThrust ? 2.5f : 1.8f;

    if (progress < 0.25f) {
        // Preparation phase - maintain correct angle
        float prepProgress = progress / 0.25f;
        Vector3 prepRotation = m_AttackRotationStart;

        // Slight backward tilt for preparation
        prepRotation.x = m_AttackRotationStart.x + XM_PI * 0.05f * prepProgress;

        m_Sword->SetRotation(prepRotation);

        Vector3 backOffset = playerForward * (backPullDistance * prepProgress);
        Vector3 newPos = m_Sword->GetPosition() + backOffset;
        m_Sword->SetPosition(newPos);
    }
    else if (progress < 0.6f) {
        // Thrust phase - smooth rotation interpolation
        float thrustProgress = (progress - 0.25f) / 0.35f;

        // Smooth transition from preparation angle to target angle
        Vector3 startRot = m_AttackRotationStart;
        startRot.x += XM_PI * 0.05f; // Match preparation phase tilt

        Vector3 currentRotation = LerpRotation(startRot, m_AttackRotationTarget, EaseInOutQuad(thrustProgress));
        m_Sword->SetRotation(currentRotation);

        Vector3 thrustOffset = playerForward * (forwardDistance * thrustProgress);
        Vector3 newPos = m_Sword->GetPosition() + thrustOffset;
        m_Sword->SetPosition(newPos);
    }
    else {
        // Retract phase - maintain target rotation
        m_Sword->SetRotation(m_AttackRotationTarget);

        float retractProgress = (progress - 0.6f) / 0.4f;

        if (isSecondThrust) {
            float easedRetract = EaseInOutQuart(retractProgress);
            Vector3 thrustOffset = playerForward * (forwardDistance * (1.0f - easedRetract));
            Vector3 newPos = m_Sword->GetPosition() + thrustOffset;
            m_Sword->SetPosition(newPos);

            if (retractProgress > 0.8f) {
                m_Sword->SetPosition(m_Sword->GetPosition());
            }
        }
        else {
            Vector3 thrustOffset = playerForward * (forwardDistance * (1.0f - retractProgress));
            Vector3 newPos = m_Sword->GetPosition() + thrustOffset;
            m_Sword->SetPosition(newPos);
        }
    }
}

void SwordAnimationManager::UpdateUppercutAnimation(float progress) {
    if (!m_Sword) return;

    Vector3 playerForward = CalculatePlayerForward();
    Vector3 uppercutPosition = m_PlayerPosition + playerForward * 2.5f;
    uppercutPosition.y = m_PlayerPosition.y + 0.5f + (sinf(progress * XM_PI) * 0.5f); // Add vertical float

    // Update position
    m_Sword->SetPosition(uppercutPosition);

    // Maintain rotation animation
    Vector3 lerpedRotation = LerpRotation(m_AttackRotationStart, m_AttackRotationTarget, EaseInOutQuad(progress));
    m_Sword->SetRotation(lerpedRotation);
}

void SwordAnimationManager::UpdateSweepAnimation(float progress) {
    if (!m_Sword) return;

    if (progress < 0.05f) {
        // Quick move to left starting position
        float prepProgress = progress / 0.05f;
        Vector3 lerpedPos = LerpPosition(m_Sword->GetPosition(), m_SweepLeftPos, prepProgress);
        m_Sword->SetPosition(lerpedPos);
        m_Sword->SetRotation(m_AttackRotationStart);
    }
    else if (progress < 0.75f) {
        // Sweep phase - arc movement from left to right
        float sweepProgress = (progress - 0.05f) / 0.7f;
        Vector3 currentPos = CalculateArcPosition(sweepProgress);
        m_Sword->SetPosition(currentPos);

        // Dynamically adjust angle based on movement direction
        Vector3 moveDirection = CalculateArcDirection(sweepProgress);
        if (moveDirection.length() > 0.1f) {
            moveDirection.normalize();
            float dynamicYaw = atan2f(moveDirection.x, moveDirection.z);
            m_Sword->SetRotation(Vector3(0.0f, dynamicYaw, 0.0f));
        }
    }
    else {
        // End rotation phase (75%-100%)
        float rotationProgress = (progress - 0.75f) / 0.25f;

        // Maintain sweep end position
        m_Sword->SetPosition(m_SweepRightPos);

        // Complete rotation at end position
        float baseYaw = atan2f(m_SweepRightPos.x - m_PlayerPosition.x,
            m_SweepRightPos.z - m_PlayerPosition.z);
        float rotationAngle = baseYaw + (rotationProgress * XM_2PI); // Full rotation

        m_Sword->SetRotation(Vector3(0.0f, rotationAngle, 0.0f));

        // Slight vertical float during rotation
        float floatOffset = sinf(rotationProgress * XM_2PI * 2) * 0.1f;
        Vector3 floatPos = m_SweepRightPos;
        floatPos.y += floatOffset;
        m_Sword->SetPosition(floatPos);
    }
}

void SwordAnimationManager::UpdateCircleSweepAnimation(float progress) {
    if (!m_Sword) return;

    m_CircleCenter = m_PlayerPosition;
    m_CircleCenter.y += 1.2f; // Slightly elevated

    // Start from right, rotate counterclockwise for two full circles
    float totalRotation = XM_2PI * 2.0f; // Two circles = 720 degrees
    float startAngle = -XM_2PI; // Start from right

    // Current angle - counterclockwise from right
    float currentAngle = startAngle + (progress * totalRotation);

    // Calculate sword position on circular path
    Vector3 circlePos;
    circlePos.x = m_CircleCenter.x + cosf(currentAngle) * m_CircleRadius;
    circlePos.y = m_CircleCenter.y + sinf(progress * XM_PI) * 0.3f; // Slight vertical float
    circlePos.z = m_CircleCenter.z + sinf(currentAngle) * m_CircleRadius;

    // Update sword position
    m_Sword->SetPosition(circlePos);

    // Calculate tangent direction for sword orientation
    Vector3 tangentDirection;
    tangentDirection.x = -sinf(currentAngle); // Tangent X component
    tangentDirection.y = 0.0f;
    tangentDirection.z = cosf(currentAngle);  // Tangent Z component

    if (tangentDirection.length() > 0.1f) {
        tangentDirection.normalize();
        float yaw = atan2f(tangentDirection.x, tangentDirection.z);

        Vector3 rotation = m_Sword->GetRotation();
        rotation.y = yaw;
        rotation.z = currentAngle; // Sync sword rotation with path rotation
        m_Sword->SetRotation(rotation);
    }
}

void SwordAnimationManager::UpdateBarrageAnimation(float progress) {
    if (!m_Sword) return;

    // Initialize barrage on first entry
    if (!m_IsBarrageInitialized) {
        InitializeBarrageAnimation();
    }

    // Barrage divided into three phases
    if (progress < 0.2f) {
        // Phase 1: Move to launch position and charge
        float prepProgress = progress / 0.2f;
        Vector3 targetPos = LerpPosition(m_Sword->GetPosition(), m_BarrageStartPos, prepProgress);
        m_Sword->SetPosition(targetPos);

        // Vibration effect during charge
        float chargeShake = sinf(prepProgress * XM_PI * 10) * 0.1f * prepProgress;
        Vector3 shakeOffset = Vector3(chargeShake, chargeShake * 0.5f, 0);
        m_Sword->SetPosition(m_Sword->GetPosition() + shakeOffset);

        // Set orientation toward attack direction
        float playerYaw = m_PlayerRotation.y;
        float swordYaw = playerYaw + XM_PI / 2;
        m_Sword->SetRotation(Vector3(0.0f, swordYaw, 0.0f));
    }
    else if (progress < 0.9f) {
        // Phase 2: Rapid consecutive strikes
        float strikeProgress = (progress - 0.2f) / 0.7f;

        // Calculate which strike is currently executing
        int totalStrikes = 25; // Total number of strikes
        int currentStrike = (int)(strikeProgress * totalStrikes);
        float singleStrikeProgress = (strikeProgress * totalStrikes) - currentStrike;

        // Animation for each individual strike
        Vector3 basePos = m_BarrageStartPos;
        if (singleStrikeProgress < 0.3f) {
            // Preparation: slight pull back
            float pullProgress = singleStrikeProgress / 0.3f;
            Vector3 pullOffset = m_BarrageDirection * (-0.3f * pullProgress);
            m_Sword->SetPosition(basePos + pullOffset);
        }
        else if (singleStrikeProgress < 0.7f) {
            // Strike: rapid forward thrust
            float thrustProgress = (singleStrikeProgress - 0.3f) / 0.4f;
            Vector3 thrustOffset = m_BarrageDirection * (1.5f * EaseInOutQuad(thrustProgress));
            m_Sword->SetPosition(basePos + thrustOffset);
        }
        else {
            // Retract: quick return to original position
            float retractProgress = (singleStrikeProgress - 0.7f) / 0.3f;
            Vector3 thrustOffset = m_BarrageDirection * (1.5f * (1.0f - retractProgress));
            m_Sword->SetPosition(basePos + thrustOffset);
        }

        // Random slight offset for each strike position
        if (currentStrike % 3 == 0) { // Change position every 3 strikes
            float randomX = (sinf(currentStrike * 0.7f) * 0.8f);
            float randomZ = (cosf(currentStrike * 0.9f) * 0.8f);
            Vector3 randomOffset = Vector3(randomX, 0, randomZ);
            m_Sword->SetPosition(m_Sword->GetPosition() + randomOffset);
        }

        // High-frequency vibration effect
        float vibration = sinf(strikeProgress * XM_PI * 60) * 0.05f;
        Vector3 vibOffset = Vector3(vibration, vibration * 0.3f, 0);
        m_Sword->SetPosition(m_Sword->GetPosition() + vibOffset);

        // Maintain attack direction with vibration
        float playerYaw = m_PlayerRotation.y;
        float swordYaw = playerYaw + XM_PI / 2;
        float yawShake = sinf(strikeProgress * XM_PI * 40) * 0.1f;
        m_Sword->SetRotation(Vector3(0.0f, swordYaw + yawShake, vibration * 2));
    }
    else {
        // Phase 3: Ending and return
        float endProgress = (progress - 0.9f) / 0.1f;

        // Smooth return to start position
        Vector3 returnPos = LerpPosition(m_BarrageStartPos, m_BarrageStartPos, endProgress);
        m_Sword->SetPosition(returnPos);

        // Ending rotation
        float playerYaw = m_PlayerRotation.y;
        float swordYaw = playerYaw + XM_PI / 2;
        float endRotation = swordYaw + (endProgress * XM_2PI); // Final full rotation
        m_Sword->SetRotation(Vector3(0.0f, endRotation, 0.0f));
    }
}

void SwordAnimationManager::UpdateSpinningAnimation() {
    if (!m_Sword || !m_IsSpinning) return;

    Vector3 currentRotation = m_Sword->GetRotation();
    Vector3 newRotation = currentRotation;

    newRotation.x += m_RotationSpeed.x * 0.016f;
    newRotation.y += m_RotationSpeed.y * 0.016f;
    newRotation.z += m_RotationSpeed.z * 0.016f;

    // Keep angle in reasonable range
    if (newRotation.y > XM_2PI) newRotation.y -= XM_2PI;
    if (newRotation.y < 0) newRotation.y += XM_2PI;

    m_Sword->SetRotation(newRotation);
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Animation Setup Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::SetupThrustAnimation(int comboIndex) {
    if (!m_Sword) return;

    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    m_AttackRotationStart = Vector3(XM_PI / 2, swordYaw, 0.0f);
    m_AttackRotationTarget = Vector3(XM_PI / 2, swordYaw, 0.0f);
}

void SwordAnimationManager::SetupUppercutAnimation() {
    if (!m_Sword) return;

    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    Vector3 playerForward = CalculatePlayerForward();

    Vector3 uppercutPosition = m_PlayerPosition + playerForward * 2.5f; // 2 units in front of player
    uppercutPosition.y = m_PlayerPosition.y + 0.5f; // Slightly elevated

    m_Sword->SetPosition(uppercutPosition);

    Vector3 startAngle = Vector3(0.0f, swordYaw, -235.0f * XM_PI / 180.0f);
    startAngle = NormalizeAngleLocal(startAngle);

    Vector3 endAngle = Vector3(
        3990.0f * XM_PI / 180.0f + XM_2PI,
        swordYaw + 3.8f * XM_PI / 180.0f,
        1670.0f * XM_PI / 180.0f + XM_2PI
    );
    endAngle = NormalizeAngleLocal(endAngle);

    m_AttackRotationStart = startAngle;
    m_AttackRotationTarget = endAngle;

    SetSpinning(true, Vector3(1.0f, 2.0f, 1.5f));
}

void SwordAnimationManager::SetupSweepAnimation() {
    if (!m_Sword) return;

    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    m_AttackRotationStart = Vector3(0.0f, swordYaw, 0.0f);
    m_AttackRotationTarget = Vector3(0.0f, swordYaw, 0.0f);

    Vector3 attackDirection = CalculatePlayerForward();
    CalculateSweepPositions(attackDirection);
}

void SwordAnimationManager::SetupCircleSweepAnimation() {
    if (!m_Sword) return;

    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    m_AttackRotationStart = Vector3(0.0f, swordYaw, 0.0f);
    m_AttackRotationTarget = Vector3(0.0f, swordYaw + XM_2PI * 2, 0.0f); // Two full rotations

    m_CircleCenter = m_PlayerPosition;
    m_CircleCenter.y += 1.2f;
    m_CircleRadius = 3.0f;

    SetSpinning(true, Vector3(0.0f, 3.0f, 1.2f)); // High-speed rotation during circle
}

void SwordAnimationManager::SetupBarrageAnimation() {
    if (!m_Sword) return;

    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    m_AttackRotationStart = Vector3(0.0f, swordYaw, 0.0f);
    m_AttackRotationTarget = Vector3(0.0f, swordYaw, 0.0f);

    m_IsBarrageInitialized = false;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Helper Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

Vector3 SwordAnimationManager::CalculatePlayerForward() const {
    return Vector3(
        sinf(m_PlayerRotation.y),
        0.0f,
        cosf(m_PlayerRotation.y)
    );
}

Vector3 SwordAnimationManager::NormalizeAngle(Vector3 angle) const {
    return NormalizeAngleLocal(angle);
}

Vector3 SwordAnimationManager::LerpRotation(const Vector3& start, const Vector3& end, float t) const {
    Vector3 result;
    result.x = start.x + (end.x - start.x) * t;
    result.y = start.y + (end.y - start.y) * t;
    result.z = start.z + (end.z - start.z) * t;
    return result;
}

Vector3 SwordAnimationManager::LerpPosition(const Vector3& start, const Vector3& end, float t) const {
    return Vector3(
        start.x + (end.x - start.x) * t,
        start.y + (end.y - start.y) * t,
        start.z + (end.z - start.z) * t
    );
}

float SwordAnimationManager::EaseInOutQuad(float t) const {
    return t < 0.5f ? 2.0f * t * t : 1.0f - pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;
}

float SwordAnimationManager::EaseInOutQuart(float t) const {
    return t < 0.5f ? 8.0f * t * t * t * t : 1.0f - pow(-2.0f * t + 2.0f, 4.0f) / 2.0f;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Sweep-Related Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::CalculateSweepPositions(const Vector3& attackDirection) {
    // Sweep center fixed in front of player
    m_SweepCenterPos = m_PlayerPosition + attackDirection * 1.5f; // Attack distance
    m_SweepCenterPos.y = m_PlayerPosition.y + 1.0f;

    // Calculate left-right vectors (perpendicular to player direction)
    Vector3 rightVector = Vector3(attackDirection.z, 0.0f, -attackDirection.x);
    Vector3 leftVector = rightVector * -1.0f;

    float sweepRadius = 3.0f; // Increased sweep range

    // Left starting position (player's left side)
    m_SweepLeftPos = m_SweepCenterPos + leftVector * sweepRadius;

    // Right ending position (player's right side)
    m_SweepRightPos = m_SweepCenterPos + rightVector * sweepRadius;

    // Ensure proper height
    m_SweepLeftPos.y = m_PlayerPosition.y + 1.2f;
    m_SweepRightPos.y = m_PlayerPosition.y + 1.2f;
}

Vector3 SwordAnimationManager::CalculateArcPosition(float t) const {
    Vector3 P0 = m_SweepLeftPos;
    Vector3 P3 = m_SweepRightPos;

    Vector3 attackDirection = (m_SweepCenterPos - m_PlayerPosition);
    attackDirection.y = 0.0f;
    attackDirection.normalize();

    Vector3 P1 = m_SweepLeftPos + attackDirection * 1.5f;
    Vector3 P2 = m_SweepRightPos + attackDirection * 1.5f;

    // Cubic Bezier curve formula
    float u = 1.0f - t;
    float coeff0 = u * u * u;
    float coeff1 = 3.0f * u * u * t;
    float coeff2 = 3.0f * u * t * t;
    float coeff3 = t * t * t;

    Vector3 result = P0 * coeff0 + P1 * coeff1 + P2 * coeff2 + P3 * coeff3;
    return result;
}

Vector3 SwordAnimationManager::CalculateArcDirection(float t) const {
    Vector3 P0 = m_SweepLeftPos;
    Vector3 P3 = m_SweepRightPos;

    Vector3 attackDirection = (m_SweepCenterPos - m_PlayerPosition);
    attackDirection.y = 0.0f;
    attackDirection.normalize();

    Vector3 P1 = m_SweepLeftPos + attackDirection * 1.5f;
    Vector3 P2 = m_SweepRightPos + attackDirection * 1.5f;

    // Derivative of Bezier curve
    float u = 1.0f - t;
    float coeff0 = -3.0f * u * u;
    float coeff1 = 3.0f * u * u - 6.0f * u * t;
    float coeff2 = 6.0f * u * t - 3.0f * t * t;
    float coeff3 = 3.0f * t * t;

    Vector3 derivative = P0 * coeff0 + P1 * coeff1 + P2 * coeff2 + P3 * coeff3;
    return derivative;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Barrage-Related Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAnimationManager::InitializeBarrageAnimation() {
    if (!m_Sword) return;

    m_IsBarrageInitialized = true;

    Vector3 playerForward = CalculatePlayerForward();
    m_BarrageStartPos = m_PlayerPosition + playerForward * 2.5f;
    m_BarrageStartPos.y = m_PlayerPosition.y + 1.0f;
    m_BarrageDirection = playerForward;

    m_Sword->SetPosition(m_BarrageStartPos);
}

void SwordAnimationManager::UpdateBarragePosition(float progress) {
    if (!m_Sword) return;

    // Hovering movement in target area during combo
    float hoverX = sinf(progress * XM_2PI * 3) * 0.2f;
    float hoverY = sinf(progress * XM_2PI * 2) * 0.1f;

    Vector3 newPos = m_BarrageStartPos;
    newPos.x += hoverX * 0.01f;
    newPos.y += hoverY * 0.01f;

    m_Sword->SetPosition(newPos);

    // Maintain attack direction
    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    Vector3 rotation = m_Sword->GetRotation();
    rotation.y = swordYaw;
    rotation.x = 0.0f;
    m_Sword->SetRotation(rotation);
}

void SwordAnimationManager::ApplyBarrageStrikeAnimation(float strikeProgress) {
    if (!m_Sword || strikeProgress <= 0.0f) return;

    // Strike animation: rapid forward then retract
    Vector3 strikeOffset = Vector3::Zero();

    if (strikeProgress < 0.3f) {
        // Preparation phase: slight pull back
        float prepProgress = strikeProgress / 0.3f;
        strikeOffset = m_BarrageDirection * (-0.6f * prepProgress);
    }
    else if (strikeProgress < 0.7f) {
        // Strike phase: rapid forward
        float thrustProgress = (strikeProgress - 0.3f) / 0.4f;
        strikeOffset = m_BarrageDirection * (2.0f * EaseInOutQuad(thrustProgress));
    }
    else {
        // Retract phase: return to start position
        float retractProgress = (strikeProgress - 0.7f) / 0.3f;
        strikeOffset = m_BarrageDirection * (2.0f * (1.0f - retractProgress));
    }

    m_Sword->SetPosition(m_BarrageStartPos + strikeOffset);

    // Rotation animation: rapid vibration effect
    float playerYaw = m_PlayerRotation.y;
    float swordYaw = playerYaw + XM_PI / 2;

    Vector3 rotation = m_Sword->GetRotation();
    rotation.y = swordYaw;
    rotation.x = 0.0f;
    rotation.z = sinf(strikeProgress * XM_PI * 6) * 0.25f; // Slight vibration
    m_Sword->SetRotation(rotation);
}