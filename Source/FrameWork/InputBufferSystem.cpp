// ========== InputBufferSystem.cpp ==========
#include "InputBufferSystem.h"
#include <stdio.h>
#include <algorithm>

InputBufferSystem::InputBufferSystem() {
    // 初始化默认参数
    m_HasBufferedInput = false;
    m_BufferedInputTime = 0.0f;
    m_BufferWindow = 0.3f;              // 300ms缓冲窗口
    m_CurrentTime = 0.0f;

    m_IsAttacking = false;
    m_AttackStartTime = 0.0f;
    m_AttackDuration = 0.0f;
    m_InputAcceptThreshold = 0.6f;      // 60%进度后接受输入

    // 统计初始化
    m_BufferedCount = 0;
    m_ExecutedCount = 0;
    m_RejectedCount = 0;

}

void InputBufferSystem::Update(float deltaTime) {
    m_CurrentTime += deltaTime;

    // 清理过期的缓冲输入
    if (m_HasBufferedInput) {
        float bufferAge = m_CurrentTime - m_BufferedInputTime;
        if (bufferAge > m_BufferWindow) {
            m_HasBufferedInput = false;
        }
    }

    // 检查是否可以执行缓冲的输入
    if (m_HasBufferedInput && CanExecuteBufferedInput()) {
        float bufferTime = m_CurrentTime - m_BufferedInputTime;

        m_HasBufferedInput = false;
        if (m_OnExecuteAttack) {
            m_OnExecuteAttack();
            m_ExecutedCount++;
        }
    }
}

InputResult InputBufferSystem::ProcessInput() {
    // 1. 检查是否可以立即执行
    if (CanImmediatelyExecute()) {
        printf(" Immediate execution\n");
        if (m_OnExecuteAttack) {
            m_OnExecuteAttack();
            m_ExecutedCount++;
        }
        return InputResult::EXECUTED;
    }

    // 2. 检查是否可以缓冲
    if (CanBufferInput()) {
        if (!m_HasBufferedInput) {
            m_HasBufferedInput = true;
            m_BufferedInputTime = m_CurrentTime;
            m_BufferedCount++;
            printf(" Input buffered (%.1f%% attack progress)\n",
                GetAttackProgress() * 100);
            return InputResult::BUFFERED;
        }
        else {
            printf(" Input ignored (already buffered)\n");
            m_RejectedCount++;
            return InputResult::REJECTED;
        }
    }

    // 3. 拒绝输入
    printf(" Input rejected (outside buffer window)\n");
    m_RejectedCount++;
    return InputResult::REJECTED;
}

void InputBufferSystem::StartAttack(float duration) {
    m_IsAttacking = true;
    m_AttackStartTime = m_CurrentTime;
    m_AttackDuration = duration;

    printf(" Attack started (duration: %.2fs)\n", duration);
}

void InputBufferSystem::EndAttack() {
    if (m_IsAttacking) {
        float actualDuration = m_CurrentTime - m_AttackStartTime;
        printf(" Attack ended (actual duration: %.2fs)\n", actualDuration);
    }

    m_IsAttacking = false;
    m_AttackStartTime = 0.0f;
    m_AttackDuration = 0.0f;
}

void InputBufferSystem::Reset() {
    m_HasBufferedInput = false;
    m_IsAttacking = false;
    m_CurrentTime = 0.0f;

    printf(" InputBufferSystem reset\n");
}

float InputBufferSystem::GetAttackProgress() const {
    if (!m_IsAttacking || m_AttackDuration <= 0.0f) {
        return 1.0f;
    }

    float elapsed = m_CurrentTime - m_AttackStartTime;
    return std::min(elapsed / m_AttackDuration, 1.0f);
}

bool InputBufferSystem::CanImmediatelyExecute() const {
    // 检查外部条件
    if (m_CanAttackCheck && !m_CanAttackCheck()) {
        return false;
    }

    // 如果不在攻击状态，可以立即执行
    if (!m_IsAttacking) {
        return true;
    }

    // 如果在攻击状态，检查是否到了可以接受输入的阶段
    return GetAttackProgress() >= m_InputAcceptThreshold;
}

bool InputBufferSystem::CanExecuteBufferedInput() const {
    // 检查外部条件
    if (m_CanAttackCheck && !m_CanAttackCheck()) {
        return false;
    }

    // 如果不在攻击状态，可以执行
    if (!m_IsAttacking) {
        return true;
    }

    // 检查攻击进度
    return GetAttackProgress() >= m_InputAcceptThreshold;
}

bool InputBufferSystem::CanBufferInput() const {
    // 只在攻击状态下缓冲输入
    if (!m_IsAttacking) {
        return false;
    }

    // 只在攻击早期阶段缓冲
    return GetAttackProgress() < m_InputAcceptThreshold;
}

void InputBufferSystem::PrintStats() const {
    printf("\n InputBufferSystem Stats:\n");
    printf("   Executed: %d\n", m_ExecutedCount);
    printf("   Buffered: %d\n", m_BufferedCount);
    printf("   Rejected: %d\n", m_RejectedCount);
    printf("   Current State: %s\n", m_IsAttacking ? "Attacking" : "Idle");
    if (m_IsAttacking) {
        printf("   Attack Progress: %.1f%%\n", GetAttackProgress() * 100);
    }
    if (m_HasBufferedInput) {
        printf("   Buffered Input Age: %.2fs\n", m_CurrentTime - m_BufferedInputTime);
    }
    printf("\n");
}
