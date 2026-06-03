#include "JumpSlamAttack.h"
#include "Enemy/BossEnemy.h"
#include "FrameWork/player.h"
#include "FrameWork/manager.h"
#include "Scene/scene.h"
#include "BossCombat/AttackWarning.h"
#include "Animation/AnimationModel.h"

JumpSlamAttack::JumpSlamAttack(Boss* boss, const AttackConfig& config)
    : BossAttackPattern(boss, config)
{
    m_IsInAir = false;
    m_IsHovering = false;
    m_IsRising = false;
    m_IsFalling = false;

    m_HoverTimer = 0.0f;
    m_HoverDuration = 2.0f;

    // 地面蓄力阶段
    m_GroundWindupDuration = 0.3f;
    m_GroundWindupTimer = 0.0f;
    m_GroundWindupFrames = 20;

    //落地保持阶段
    m_LandingHoldDuration = 1.0f;  // 落地定格 1 秒
    m_LandingHoldTimer = 0.0f;
    m_IsLandingHold = false;

    m_IsPartOfCombo = false;
    m_IsLastInCombo = false;
    m_ComboJumpIndex = 0;

    // 上升时间计算
    float totalRiseTime = (config.telegraphDuration - m_GroundWindupDuration) + config.windupDuration;

    m_RiseSpeed = 40.0f;
    m_JumpHeight = 50.0f;
    m_FallSpeed = 60.0f;

    m_LaunchPosition = Vector3::Zero();
    m_LandPosition = Vector3::Zero();
    m_WarningFollowsPlayer = false;
    m_TargetLocked = false;
    m_WarningFollowTime = 0.0f;
    m_WarningLockDelay = 1.5f;

    m_IsJumpAttack = true;
    m_HasSavedJumpTarget = false;
    m_JumpTargetPosition = Vector3::Zero();

}
void JumpSlamAttack::OnTelegraphStart()
{

    if (m_Boss) {
        m_LaunchPosition = m_Boss->GetPosition();
    }

    // 启动警示圈跟随
    m_WarningFollowsPlayer = true;
    m_TargetLocked = false;
    m_WarningFollowTime = 0.0f;
    m_IsInAir = false;
    m_IsRising = false;
    m_IsHovering = false;
    m_IsFalling = false;
    m_GroundWindupTimer = 0.0f;

    if (m_IsPartOfCombo && m_ComboJumpIndex > 0) {
        printf("[JumpSlam] Combo jump %d - SKIPPING ground windup!\n", m_ComboJumpIndex + 1);
        m_GroundWindupTimer = m_GroundWindupDuration;  // 直接跳过
        m_IsInAir = true;
        m_IsRising = true;
    }

    // 调用父类方法创建警示圈
    BossAttackPattern::OnTelegraphStart();

    if (m_Warning) {
        UpdateWarningFollow();
        m_Warning->SetDuration(m_Config.telegraphDuration + m_Config.windupDuration + m_HoverDuration);
    }

    printf("  Boss starts rising...\n");
}

void JumpSlamAttack::OnWindupStart()
{

    m_IsRising = true;
    m_WarningFollowsPlayer = true;
}

void JumpSlamAttack::OnActiveStart()
{

    // 停止上升，开始悬停
    m_IsRising = false;
    m_IsHovering = true;
    m_IsFalling = false;
    m_HoverTimer = 0.0f;

    // 警示圈继续跟随（延迟锁定）
    m_WarningFollowsPlayer = true;
    m_TargetLocked = false;
    m_WarningFollowTime = 0.0f;
}

void JumpSlamAttack::OnRecoveryStart()
{
    // 销毁攻击碰撞体
    if (m_HitBox) {
        m_HitBox->SetDestroy();
        m_HitBox = nullptr;
    }

    if (m_IsPartOfCombo && !m_IsLastInCombo) {
        printf("[JumpSlam] Combo jump %d - INSTANT recovery for next jump!\n", m_ComboJumpIndex + 1);
        // 将Recovery时间设为0，让连击系统立即进入下一跳
        m_Config.recoveryDuration = 0.01f;  // 极短的时间，几乎立即完成
    }
}

Vector3 JumpSlamAttack::CalculateHitboxPosition()
{
    Vector3 hitboxPosition = m_LandPosition;
    hitboxPosition.y += 1.0f;

    return hitboxPosition;
}

void JumpSlamAttack::Update(float deltaTime)
{
    m_PhaseTimer += deltaTime;

    
    if (m_CurrentPhase == AttackPhase::IDLE) {
        m_CurrentPhase = AttackPhase::TELEGRAPH;
        OnTelegraphStart();
        m_PhaseTimer = 0.0f;
        return;
    }

    // Telegraph 阶段：先地面蓄力，再升空
    if (m_CurrentPhase == AttackPhase::TELEGRAPH && !m_IsRising) {
        m_GroundWindupTimer += deltaTime;

        if (m_GroundWindupTimer >= m_GroundWindupDuration) {

            m_IsInAir = true;
            m_IsRising = true;
        }
    }

    // 警示圈跟随
    if (m_WarningFollowsPlayer) {
        m_WarningFollowTime += deltaTime;
        UpdateWarningLock();

        if (!m_TargetLocked) {
            UpdateWarningFollow();
        }
    }

    // 跳跃运动处理
    if (m_IsInAir || m_IsLandingHold) {  
        UpdateJumpMotion(deltaTime);
    }

    // 阶段转换逻辑
    switch (m_CurrentPhase) {
    case AttackPhase::TELEGRAPH:
        if (m_PhaseTimer >= m_Config.telegraphDuration) {
            m_CurrentPhase = AttackPhase::WINDUP;
            OnWindupStart();
            m_PhaseTimer = 0.0f;
        }
        break;

    case AttackPhase::WINDUP:
        if (m_PhaseTimer >= m_Config.windupDuration) {
            m_CurrentPhase = AttackPhase::ACTIVE;
            OnActiveStart();
            m_PhaseTimer = 0.0f;
        }
        break;

    case AttackPhase::ACTIVE:
        //  只有在跳跃过程中才保持 Active 阶段
        if (m_IsHovering || m_IsFalling || m_IsLandingHold) {
            // 跳跃中，不转换阶段
        }
        else {
            //跳跃完全结束，立即转 Recovery
            if (m_CurrentPhase == AttackPhase::ACTIVE) {
                m_CurrentPhase = AttackPhase::RECOVERY;
                OnRecoveryStart();
                m_PhaseTimer = 0.0f;
            }
        }
        break;

    case AttackPhase::RECOVERY:
        if (m_PhaseTimer >= m_Config.recoveryDuration) {
            printf("[JumpSlamAttack] Recovery -> Complete (%.2fs passed)\n", m_PhaseTimer);
            m_CurrentPhase = AttackPhase::COMPLETE;
            OnComplete();
        }
        break;

    case AttackPhase::COMPLETE:
        break;

    default:
        printf("[JumpSlamAttack] WARNING: Unknown phase %d\n", (int)m_CurrentPhase);
        break;
    }

    // 更新动画帧
    UpdateAnimationFrame();
}

void JumpSlamAttack::UpdateWarningFollow()
{
    if (!m_Warning) return;

    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (player) {
        Vector3 playerPos = player->GetPosition();
        m_Warning->SetPosition(playerPos);

    }
}

void JumpSlamAttack::UpdateWarningLock()
{
    if (!m_TargetLocked && m_WarningFollowTime >= m_WarningLockDelay) {
        PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
        if (player) {
            m_JumpTargetPosition = player->GetPosition();
            m_LandPosition = m_JumpTargetPosition;
            m_HasSavedJumpTarget = true;
            m_TargetLocked = true;

            if (m_Warning) {
                m_Warning->SetPosition(m_LandPosition);
            }

        }
    }
}

void JumpSlamAttack::UpdateJumpMotion(float deltaTime)
{
    if (!m_Boss) return;

    Vector3 currentPos = m_Boss->GetPosition();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 上升阶段
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsRising) {
        currentPos.y += m_RiseSpeed * deltaTime;
        float targetHeight = m_LaunchPosition.y + m_JumpHeight;

        if (currentPos.y >= targetHeight) {
            currentPos.y = targetHeight;

            if (m_CurrentPhase == AttackPhase::ACTIVE) {
                m_IsRising = false;
                m_IsHovering = true;

            }
        }

        m_Boss->SetPosition(currentPos);
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 悬停阶段：XZ 跟随目标，Y 保持
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsHovering) {
        m_HoverTimer += deltaTime;

        if (m_HasSavedJumpTarget) {
            currentPos.x = m_LandPosition.x;
            currentPos.z = m_LandPosition.z;

            m_Boss->SetPosition(currentPos);

        }

        static int hoverDebug = 0;
        if (++hoverDebug % 30 == 0) {
            printf("[UpdateJumpMotion] HOVER: Timer %.2f/%.2f\n",
                m_HoverTimer, m_HoverDuration);
        }

        if (m_HoverTimer >= m_HoverDuration) {
            m_IsHovering = false;
            m_IsFalling = true;

            if (!m_HasSavedJumpTarget) {
                PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
                if (player) {
                    m_JumpTargetPosition = player->GetPosition();
                    m_LandPosition = m_JumpTargetPosition;
                    m_HasSavedJumpTarget = true;
                }
            }

            if (m_Warning) {
                m_Warning->SetDestroy();
                m_Warning = nullptr;
            }

        }

        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 下落阶段
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsFalling) {
        currentPos.y -= m_FallSpeed * deltaTime;

        // 检查是否落地
        if (currentPos.y <= m_LandPosition.y) {
            currentPos.y = m_LandPosition.y;
            // XZ 应该已经在正确位置了，但为了保险再设置一次
            currentPos.x = m_LandPosition.x;
            currentPos.z = m_LandPosition.z;

            m_IsInAir = false;
            m_IsFalling = false;
            m_IsLandingHold = true;
            m_LandingHoldTimer = 0.0f;


            BossAttackPattern::OnActiveStart();
            CheckHit();
        }

        m_Boss->SetPosition(currentPos);
        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 落地定格阶段
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsLandingHold) {
        m_LandingHoldTimer += deltaTime;


        if (m_LandingHoldTimer >= m_LandingHoldDuration) {
            m_IsLandingHold = false;

            m_CurrentPhase = AttackPhase::RECOVERY;
            m_PhaseTimer = 0.0f;
            OnRecoveryStart();
        }

        return;
    }
}

void JumpSlamAttack::UpdateAnimationFrame()
{
    AnimationModel* animModel = m_Boss->GetAnimationModel();
    if (!animModel) {
        m_CurrentFrame = 0;
        return;
    }

    // 获取连击时的帧范围
    int startFrame = GetComboStartFrame();
    int endFrame = GetComboEndFrame();

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 1: 地面蓄力 (0-20 帧)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_CurrentPhase == AttackPhase::TELEGRAPH && !m_IsRising) {
        // 如果是连击中的非首跳，直接跳到20帧
        if (m_IsPartOfCombo && m_ComboJumpIndex > 0) {
            m_CurrentFrame = GROUND_WINDUP_END;
            return;
        }

        float windupProgress = m_GroundWindupTimer / m_GroundWindupDuration;
        windupProgress = std::max(0.0f, std::min(1.0f, windupProgress));

        m_CurrentFrame = (int)(windupProgress * m_GroundWindupFrames);
        m_CurrentFrame = std::min(m_CurrentFrame, m_GroundWindupFrames);

        return;
    }

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 2: 上升 (20-70 帧)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    if (m_IsRising) {
        if (m_Boss) {
            float currentHeight = m_Boss->GetPosition().y - m_LaunchPosition.y;
            float riseProgress = currentHeight / m_JumpHeight;
            riseProgress = std::max(0.0f, std::min(1.0f, riseProgress));

            int riseFrameStart = RAISE_HAND_START;  // 20
            int riseFrameEnd = RAISE_HAND_END;      // 70

            m_CurrentFrame = riseFrameStart + (int)(riseProgress * (riseFrameEnd - riseFrameStart));
            m_CurrentFrame = std::min(m_CurrentFrame, riseFrameEnd);
        }
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 3: 悬停 (70 帧)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    else if (m_IsHovering) {
        m_CurrentFrame = RAISE_HAND_END;  // 70
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 4: 下落 (71-120 帧)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    else if (m_IsFalling) {
        if (m_Boss) {
            float currentHeight = m_Boss->GetPosition().y - m_LandPosition.y;
            float fallProgress = 1.0f - (currentHeight / m_JumpHeight);
            fallProgress = std::max(0.0f, std::min(1.0f, fallProgress));

            m_CurrentFrame = SLAM_START + (int)(fallProgress * (SLAM_IMPACT - SLAM_START));
            m_CurrentFrame = std::min(m_CurrentFrame, SLAM_IMPACT);
        }
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 5: 落地定格 (120 帧，保持 1 秒)
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    else if (m_IsLandingHold) {
        m_CurrentFrame = SLAM_IMPACT;  // 120 帧
    }
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 阶段 6: Recovery
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    else if (m_CurrentPhase == AttackPhase::RECOVERY) {
        if (m_IsPartOfCombo && !m_IsLastInCombo) {
            // 连击中间跳：停留在120帧，不播放恢复动画
            m_CurrentFrame = SLAM_IMPACT;
            printf("[JumpSlam] Combo jump %d - Holding at frame 120\n", m_ComboJumpIndex + 1);
        }
        else {
            // 最后一跳或单次攻击：播放完整恢复动画
            float progress = m_PhaseTimer / m_Config.recoveryDuration;
            m_CurrentFrame = SLAM_IMPACT + 1 + (int)(progress * (endFrame - SLAM_IMPACT - 1));
            m_CurrentFrame = std::min(m_CurrentFrame, endFrame);
        }
    }
    else {
        m_CurrentFrame = startFrame;
    }
}

void JumpSlamAttack::SetComboInfo(bool isPartOfCombo, bool isLastInCombo, int comboIndex) {
    m_IsPartOfCombo = isPartOfCombo;
    m_IsLastInCombo = isLastInCombo;
    m_ComboJumpIndex = comboIndex;

    
    printf("[JumpSlam] Combo Info: isCombo=%d, isLast=%d, index=%d\n",
        isPartOfCombo, isLastInCombo, comboIndex);
}

int JumpSlamAttack::GetComboStartFrame() const {
    // 第一跳从0帧开始，后续跳从20帧开始
    return (m_ComboJumpIndex == 0) ? 0 : GROUND_WINDUP_END;
}

int JumpSlamAttack::GetComboEndFrame() const {
    // 最后一跳播放到160帧，其他跳到120帧
    return m_IsLastInCombo ? SLAM_END : SLAM_IMPACT;
}