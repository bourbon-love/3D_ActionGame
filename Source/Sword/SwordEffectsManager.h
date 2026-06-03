// ========== SwordEffectsManager.h ==========
// 飛剣エフェクト統合管理システム
// 軌跡・パーティクル・ヒット演出・五行剣気など全ての視覚エフェクトを一元管理。
// 攻撃タイプに応じてエフェクトの色・規模・パターンを動的に変更する。
// 音響効果の再生も統合し、視覚と聴覚の演出を協調させる。
#pragma once
#include "FrameWork\vector3.h"
#include <string>
#include <d3d11.h>
#include <DirectXMath.h>  
#include "Sword\SwordAura.h"
using namespace DirectX; 


class FlyingSword;
class SwordTrail;
class Particle;
class Audio;
// 特效类型枚举
enum class SwordEffectType {
    Trail,
    HitSpark,
    AttackAura,
    SpinEffect,
    BarrageEffect
};


struct WuXingAura {
    bool isActive;
    WuXingElement currentElement;
    float intensity;
    float pulseTimer;
    XMFLOAT4 primaryColor;
    XMFLOAT4 secondaryColor;
    float spawnRate;
};

class SwordEffectsManager {
public:
    SwordEffectsManager(FlyingSword* sword);
    ~SwordEffectsManager();

    // === 主要更新接口 ===
    void Update(float deltaTime);

    // === 特效控制接口 ===
    void EnableTrailEffect(bool enable);
    void TriggerHitEffect(const Vector3& position, const std::string& attackType);
    void StartAttackAura(const std::string& attackType);
    void StopAttackAura();
    void SetSpinEffect(bool enable);

    // === 音效控制接口 ===
    void PlayAttackSound(const std::string& attackType);
    void PlayFlyingSound(bool enable);
    void PlayHitSound();

    // === 配置接口 ===
    void SetTrailProperties(float length, float width, float fadeTime);
    void SetEffectIntensity(float intensity) { m_EffectIntensity = intensity; }

    // === 粒子特效接口===
    void SetParticleCount(int count) { m_ParticleCount = count; }
    void SetSpreadRadius(float radius) { m_SpreadRadius = radius; }
    void Burst(); // 触发粒子爆发

    // === 状态查询 ===
    bool IsTrailEnabled() const { return m_TrailEnabled; }
    bool IsSpinEffectActive() const { return m_SpinEffectActive; }
    bool IsEffectEnabled() const { return m_EffectsEnabled; }

    // === 启用/禁用所有特效 ===
    void SetEnabled(bool enabled) { m_EffectsEnabled = enabled; }

    // === 五行剑气系统接口 ===
    void SetWuXingElement(WuXingElement element);
    void SetWuXingActive(bool active);
    void SetWuXingIntensity(float intensity);
    void TriggerWuXingBurst();

    // 查询接口
    WuXingElement GetCurrentWuXingElement() const { return m_WuXingAura.currentElement; }
    bool IsWuXingActive() const { return m_WuXingAura.isActive; }
private:
    // === 核心引用 ===
    FlyingSword* m_Sword;

    // === 特效对象===
    SwordTrail* m_SwordTrail;
    Particle* m_HitParticle;
    Particle* m_AttackAura;
    Particle* m_SpinEffect;

    // === 音效对象 ===
    Audio* m_AttackSE;
    Audio* m_FlyingSE;
    Audio* m_HitSE;

    // === 特效状态 ===
    bool m_EffectsEnabled;          
    bool m_TrailEnabled;
    bool m_SpinEffectActive;
    bool m_AttackAuraActive;
    float m_EffectIntensity;

    // === 剑尾轨迹参数 ===
    float m_TrailLength;
    float m_TrailWidth;
    float m_TrailFadeTime;

    // === 粒子参数 ===
    int m_ParticleCount;
    float m_SpreadRadius;

    // === 五行系统 ===
    SwordAuraRenderer* m_SwordAuraRenderer;
    WuXingAura m_WuXingAura;
    float m_WuXingUpdateTimer;
   

    // === 命中特效配置 ===
    struct HitEffectConfig {
        XMFLOAT4 color;            
        int particleCount;
        float spreadRadius;
        bool rainbowMode;
    };
    HitEffectConfig m_HitEffectConfigs[6]; 

private:
    // === 特效初始化方法 ===
    void InitializeTrailEffect();
    void InitializeParticleEffects();
    void InitializeAudioEffects();
    void InitializeHitEffectConfigs();

    // === 特效更新方法 ===
    void UpdateTrailEffect();
    void UpdateParticleEffects();

    // === 剑尖位置计算 ===
    Vector3 CalculateSwordTipPosition() const;

    // === 特效配置方法 ===
    HitEffectConfig GetHitEffectConfig(const std::string& attackType) const;
    XMFLOAT4 GetAttackAuraColor(const std::string& attackType) const;

    // === 音效辅助方法 ===
    void LoadAudioFiles();
    void CleanupAudioEffects();

    // === 特效清理方法 ===
    void CleanupEffects();

    // 五行相关方法
    void InitializeWuXingSystem();
    void ConfigureWuXingElement(WuXingElement element);
    float GetWuXingSpawnRate(WuXingElement element);
};