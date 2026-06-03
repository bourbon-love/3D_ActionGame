// ========== SwordMovementController.cpp ==========
#include "SwordMovementController.h"
#include "FlyingSword.h" 
#include "FrameWork\manager.h"
#include "FrameWork\input.h"
#include <cmath>
// === 辅助函数 ===
Vector3 LerpRotation(const Vector3& start, const Vector3& end, float t) {
    Vector3 result;
    result.x = start.x + (end.x - start.x) * t;
    result.y = start.y + (end.y - start.y) * t;
    result.z = start.z + (end.z - start.z) * t;
    return result;
}
SwordMovementController::SwordMovementController(FlyingSword* sword)
    : m_Sword(sword)
{
    // === 移动参数初始化 ===
    m_MoveSpeed = 8.0f;
    m_AttackSpeed = 15.0f;
    m_ReturnSpeed = 6.0f;

    // === 跟随参数初始化 ===
    m_FollowOffset = Vector3(0.0f, 1.5f, -2.0f);
    m_FloatAmplitude = 0.3f;
    m_FloatSpeed = 2.0f;
    m_FloatTimer = 0.0f;

    // === 位置状态初始化 ===
    m_PlayerPosition = Vector3::Zero();
    m_PlayerRotation = Vector3::Zero();
    m_TargetPosition = Vector3::Zero();
    m_StartPosition = Vector3::Zero();

    // === 攻击相关位置初始化 ===
    m_AttackDistance = 4.0f;
    m_AttackPointDistance = 3.0f;

    // === 优化参数初始化 ===
    m_UpdateTimer = 0.0f;
    m_UpdateFrequency = 0.05f;  // 20FPS更新频率
    m_CachedFollowPosition = Vector3::Zero();

}

SwordMovementController::~SwordMovementController() {
    printf("SwordMovementController destroyed\n");
}

void SwordMovementController::Update(float deltaTime) {
    // 更新浮动计时器
    m_FloatTimer += deltaTime;

    // 更新浮动动画
    UpdateFloatingAnimation();

    // 更新优化计时器
    m_UpdateTimer += deltaTime;
}

void SwordMovementController::UpdateFollowing() {
    if (!m_Sword) return;

    if (m_Sword->IsFlyingAway() || m_Sword->IsFlyingBack()) {
        return; 
    }

    if (ShouldUpdateFollowPosition(Manager::GetDeltaTime())) {
        m_CachedFollowPosition = GetFollowPosition();
        m_UpdateTimer = 0.0f;
    }

    Vector3 currentPos = m_Sword->GetPosition();
    Vector3 direction = m_CachedFollowPosition - currentPos;
    float distance = direction.length();

    // 异常距离检测 - 直接传送
    if (distance > 50.0f) {
        m_Sword->SetPosition(m_CachedFollowPosition);
        return;
    }

    // 正常跟随逻辑
    if (distance > 0.1f) {
        direction.normalize();

        // 根据距离调整移动速度
        float moveSpeed = distance > 10.0f ? m_MoveSpeed * 2.0f : m_MoveSpeed;
        Vector3 moveAmount = direction * moveSpeed * Manager::GetDeltaTime();

        if (moveAmount.length() > distance) {
            m_Sword->SetPosition(m_CachedFollowPosition);
        }
        else {
            m_Sword->SetPosition(currentPos + moveAmount);
        }
    }

    // 保持基础旋转（如果不在旋转状态）
    if (!m_Sword->IsSpinning()) {
        m_Sword->SetRotation(Vector3(0.0f, 0.0f, XM_PI / 2));
    }
}

void SwordMovementController::UpdatePreparing(float progress) {
    // 向攻击目标位置移动
    MoveToTarget(m_AttackSpeed);

    // 计算目标朝向
    Vector3 playerForward = CalculatePlayerForward();
    float targetYaw = atan2f(playerForward.x, playerForward.z);
    Vector3 targetRotation = Vector3(XM_PI / 2, targetYaw, 0.0f);

    // 平滑旋转到目标朝向
    Vector3 currentRotation = m_Sword->GetRotation();
    Vector3 lerpedRotation = LerpRotation(currentRotation, targetRotation, progress);
    m_Sword->SetRotation(lerpedRotation);
}

void SwordMovementController::UpdateReturning() {
    // 返回跟随位置
    m_TargetPosition = GetFollowPosition();
    MoveToTarget(m_ReturnSpeed);
}

void SwordMovementController::MoveToTarget(float speed) {
    if (!m_Sword) return;

    Vector3 currentPos = m_Sword->GetPosition();
    Vector3 direction = m_TargetPosition - currentPos;
    float distance = direction.length();

    if (distance > 0.1f) {
        direction.normalize();
        Vector3 moveAmount = direction * speed * Manager::GetDeltaTime();

        if (distance < moveAmount.length()) {
            m_Sword->SetPosition(m_TargetPosition);
        }
        else {
            m_Sword->SetPosition(currentPos + moveAmount);
        }
    }
}

Vector3 SwordMovementController::GetFollowPosition() const {
    if (!IsValidPosition(m_PlayerPosition)) {
        return Vector3(0.0f, 1.5f, 0.0f);
    }

    Vector3 playerForward = CalculatePlayerForward();

    Vector3 followPos = m_PlayerPosition;
    followPos += playerForward * (-2.2f);  // 在玩家身后2.2单位
    followPos.y += 1.5f;                   // 抬高1.5单位

    // 添加浮动效果
    followPos.y += GetFloatOffset();

    return followPos;
}

Vector3 SwordMovementController::GetDefaultFollowPosition() const {
    Vector3 defaultPos = m_PlayerPosition;
    defaultPos.y += 1.5f;
    defaultPos.z -= 2.2f;

    // 添加浮动效果
    defaultPos.y += GetFloatOffset();

    return defaultPos;
}

Vector3 SwordMovementController::GetAttackPosition() const {
    Vector3 mouseWorldPos = Input::GetMouseWorldPosition();
    Vector3 playerToMouse = mouseWorldPos - m_PlayerPosition;
    playerToMouse.y = 0.0f;

    if (playerToMouse.length() > 0.1f) {
        playerToMouse.normalize();
        Vector3 attackPos = m_PlayerPosition;
        attackPos += playerToMouse * m_AttackDistance;
        attackPos.y += 1.0f;
        return attackPos;
    }

    Vector3 defaultPos = m_PlayerPosition;
    defaultPos.z += m_AttackDistance;
    defaultPos.y += 1.0f;
    return defaultPos;
}

Vector3 SwordMovementController::GetVirtualAttackPoint() const {
    Vector3 playerForward = CalculatePlayerForward();
    Vector3 attackPoint = m_PlayerPosition + playerForward * m_AttackPointDistance;
    attackPoint.y = m_PlayerPosition.y + 0.5f;
    return attackPoint;
}

void SwordMovementController::SetPlayerTransform(const Vector3& position, const Vector3& rotation) {
    // 添加位置有效性检查
    if (position.length() > 1000.0f) {
        return;
    }

    m_PlayerPosition = position;
    m_PlayerRotation = rotation;

    // 如果飞剑离玩家太远，立即重置位置
    if (m_Sword) {
        float distance = CalculateDistanceToPlayer(m_Sword->GetPosition());
        if (distance > 20.0f && m_Sword->GetSwordState() == SwordState::Following) {
            Vector3 resetPos = GetFollowPosition();
            m_Sword->SetPosition(resetPos);
        }
    }
}

void SwordMovementController::SetFloating(bool enable, float amplitude, float speed) {
    m_FloatAmplitude = enable ? amplitude : 0.0f;
    m_FloatSpeed = speed;
}

bool SwordMovementController::IsValidPosition(const Vector3& pos) const {
    // 检查NaN
    if (isnan(pos.x) || isnan(pos.y) || isnan(pos.z)) {
        return false;
    }

    // 检查无穷大
    if (isinf(pos.x) || isinf(pos.y) || isinf(pos.z)) {
        return false;
    }

    // 检查合理范围（地图大小限制）
    const float MAX_COORD = 1000.0f;
    if (abs(pos.x) > MAX_COORD || abs(pos.y) > MAX_COORD || abs(pos.z) > MAX_COORD) {
        return false;
    }

    return true;
}

bool SwordMovementController::ShouldForceRecall() const {
    if (!m_Sword) return false;

    // 检查距离是否过远
    float distance = CalculateDistanceToPlayer(m_Sword->GetPosition());
    if (distance > 30.0f) {
        return true;
    }

    // 检查位置是否有效
    if (!IsValidPosition(m_Sword->GetPosition())) {
        return true;
    }

    return false;
}

void SwordMovementController::UpdateFloatingAnimation() {
    // 浮动动画逻辑保持简单
    // 实际的浮动偏移通过GetFloatOffset()获取
}

float SwordMovementController::GetFloatOffset() const {
    return sinf(m_FloatTimer * m_FloatSpeed) * m_FloatAmplitude;
}

// === 私有辅助方法实现 ===

bool SwordMovementController::ShouldUpdateFollowPosition(float deltaTime) {
    return m_UpdateTimer >= m_UpdateFrequency;
}

Vector3 SwordMovementController::CalculatePlayerForward() const {
    return Vector3(
        sinf(m_PlayerRotation.y),
        0.0f,
        cosf(m_PlayerRotation.y)
    );
}

float SwordMovementController::CalculateDistanceToPlayer(const Vector3& position) const {
    return (position - m_PlayerPosition).length();
}

