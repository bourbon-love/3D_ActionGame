// swordCursor.h
#pragma once
#include "FrameWork\gameObject.h"

class SwordCursor : public GameObject
{
public:
    enum class State {
        IDLE,           // 跟随鼠标
        FLYING,         // 自动飞行
        SWORD_DANCE,    // 舞剑表演
        EXHAUSTED,      // 力竭抖动
        FALLING,        // 下落
        RESTING,        // 休息
        WAKING_UP,       // 苏醒抖动
        HOVERING 
    };

    enum class DanceAction {
        HORIZONTAL_SLASH,   // 横扫
        THRUST,             // 前刺
        SPIN,               // 大回环
        FIGURE_EIGHT        // 8字舞花
    };

private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11ShaderResourceView* m_Texture;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11RasterizerState* m_RasterizerState;

    class Particle* m_SnowParticle;
    Vector3 m_TargetPosition;
    Vector3 m_CurrentPosition;
    float m_TiltAngle;
    float m_TargetTiltAngle;
    float m_GlowIntensity;
    bool m_IsHovering;
    int m_TrailCounter;

    bool m_AllowAutoFly;
    // 状态机
    State m_State;
    float m_StateTimer;
    Vector3 m_LastMousePosition;

    float m_IdleTimer;
    float m_IdleAngle;
    Vector3 m_FlyStartPos;
    Vector3 m_FlyEndPos;
    float m_FlyProgress;          // 0.0 -> 1.0
    float m_FlyDuration;          // 飞行持续时间
    int m_FlightCount;            // 飞行次数计数

    DanceAction m_CurrentDance;
    float m_DanceProgress;        // 0.0 -> 1.0
    Vector3 m_DanceCenter;        // 舞剑中心点
    float m_DanceRadius;          // 舞剑半径
    int m_DanceActionIndex;       // 当前动作索引

    int m_ShakeCount;           // 当前抖动次数
    int m_MaxShakes;            // 最大抖动次数
    float m_ShakeTimer;         // 抖动计时器
    float m_ShakeIntensity;     // 抖动强度
    Vector3 m_ShakeCenter;      // 抖动中心点

    Vector3 m_FallStartPos;     // 下落起点
    Vector3 m_FallEndPos;       // 下落终点
    float m_FallProgress;       // 下落进度

    float m_ThrustProgress;         // 前刺进度 (0-1)
    float m_ThrustSpeed;            // 前刺速度
    Vector3 m_ThrustBasePos;        // 前刺基础位置


    Vector3 m_RestPosition;       // 休息位置（右下角）
    float m_RestTimer;

    Vector3 ScreenToWorld(const Vector3& screenPos);

    void UpdateSnowRepulsion();
    void UpdateIdle();
    void UpdateFlying();
    void UpdateSwordDance();
    void UpdateExhausted();      
    void UpdateFalling();
    void UpdateResting();
    void UpdateWakingUp();
    void UpdateHovering();

    void StartFlying();
    void StartSwordDance();
    void StartResting();
    void StartExhausted();       
    void StartFalling();         
    void StartWakingUp();        
    void StartHovering();

    Vector3 CalculateDancePosition(DanceAction action, float progress);
    Vector3 CalculateShakeOffset(float progress);
    void GenerateNewFlyTarget();

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release();

    void SetHovering(bool hovering);
    void SetTiltAngle(float angle) { m_TargetTiltAngle = angle; }
    void TriggerClickEffect();


    void EnableAutoFly(bool enable) { m_AllowAutoFly = enable; }
    void SetSnowParticle(class Particle* particle) { m_SnowParticle = particle; }

    Vector3 GetCursorPosition() const { return m_CurrentPosition; }
    State GetState() const { return m_State; }
};