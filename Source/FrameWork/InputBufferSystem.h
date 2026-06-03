// ========== InputBufferSystem.h ==========
// 入力バッファシステム
// プレイヤーの攻撃入力を管理し、攻撃モーション中の先行入力を実現する。
// 入力タイミングを判定し、即座実行・バッファリング・拒否のいずれかを返す。
// 攻撃進行度に基づいて入力受付閾値を制御し、滑らかな連撃を可能にする。
#pragma once
#include <functional>

enum class InputResult {
    EXECUTED,    // 输入立即执行
    BUFFERED,    // 输入被缓冲
    REJECTED     // 输入被拒绝
};

class InputBufferSystem {
private:
    // === 缓冲参数 ===
    bool m_HasBufferedInput;
    float m_BufferedInputTime;
    float m_BufferWindow;              // 缓冲窗口时间（秒）
    float m_CurrentTime;               // 当前时间

    // === 攻击状态跟踪 ===
    bool m_IsAttacking;                // 是否正在攻击
    float m_AttackStartTime;           // 攻击开始时间
    float m_AttackDuration;            // 当前攻击总时长
    float m_InputAcceptThreshold;      // 接受输入的进度阈值

    // === 回调函数 ===
    std::function<void()> m_OnExecuteAttack;     // 执行攻击的回调
    std::function<bool()> m_CanAttackCheck;      // 检查是否可以攻击的回调


    // === 调试统计 ===
    int m_BufferedCount;
    int m_ExecutedCount;
    int m_RejectedCount;

public:
    InputBufferSystem();

    // === 主要接口 ===
    void Update(float deltaTime);
    InputResult ProcessInput();

    // === 状态管理 ===
    void StartAttack(float duration);
    void EndAttack();
    void Reset();

    // === 配置接口 ===
    void SetBufferWindow(float seconds) { m_BufferWindow = seconds; }
    void SetInputThreshold(float threshold) { m_InputAcceptThreshold = threshold; }
    void SetExecuteCallback(std::function<void()> callback) { m_OnExecuteAttack = callback; }
    void SetCanAttackCallback(std::function<bool()> callback) { m_CanAttackCheck = callback; }

    // === 状态查询 ===
    bool IsAttacking() const { return m_IsAttacking; }
    bool HasBufferedInput() const { return m_HasBufferedInput; }
    float GetAttackProgress() const;

    bool CanImmediatelyExecute() const;

    bool CanExecuteBufferedInput() const;

    bool CanBufferInput() const;

    // === 调试信息 ===
    void PrintStats() const;
};



