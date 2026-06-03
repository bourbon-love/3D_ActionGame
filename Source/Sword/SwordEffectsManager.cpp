// ========== SwordEffectsManager.cpp ==========
#include "Sword\SwordEffectsManager.h"
#include "FlyingSword.h"
#include "SwordTrail.h"       
#include "FrameWork\particle.h"          
#include "FrameWork\audio.h"            
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include <cmath>
#include <algorithm> 
#include "Sword\SwordAura.h"

SwordEffectsManager::SwordEffectsManager(FlyingSword* sword)
    : m_Sword(sword)
{

    // === 特效对象初始化 ===
    m_SwordTrail = nullptr;
    m_HitParticle = nullptr;
    m_AttackAura = nullptr;
    m_SpinEffect = nullptr;

    // === 音效对象初始化 ===
    m_AttackSE = nullptr;
    m_FlyingSE = nullptr;
    m_HitSE = nullptr;

    // === 特效状态初始化 ===
    m_EffectsEnabled = true;       
    m_TrailEnabled = true;
    m_SpinEffectActive = false;
    m_AttackAuraActive = false;
    m_EffectIntensity = 1.0f;

    // === 剑尾轨迹参数初始化 ===
    m_TrailLength = 0.8f;
    m_TrailWidth = 0.3f;
    m_TrailFadeTime = 0.05f;

    // === 粒子参数初始化 ===
    m_ParticleCount = 50;
    m_SpreadRadius = 1.0f;

    // === 五行系统初始化 ===
    m_WuXingAura.isActive = false;
    m_WuXingAura.currentElement = WuXingElement::METAL;
    m_WuXingAura.intensity = 1.0f;
    m_WuXingAura.pulseTimer = 0.0f;
    m_WuXingUpdateTimer = 0.0f;
    m_SwordAuraRenderer = nullptr;
   

    InitializeTrailEffect();

    InitializeParticleEffects();

    InitializeAudioEffects();

    InitializeHitEffectConfigs();

    InitializeWuXingSystem();
}

SwordEffectsManager::~SwordEffectsManager() {
    printf("      -> SwordEffectsManager destructor start\n");

    try {
        printf("        -> Cleaning audio effects\n");
        CleanupAudioEffects();

        printf("        -> Cleaning visual effects\n");
        CleanupEffects();

        printf("        -> Clearing references\n");
        m_Sword = nullptr;  

    }
    catch (...) {
        printf("        -> Exception in SwordEffectsManager destructor\n");
    }

    printf("      -> SwordEffectsManager destructor complete\n");
}


// ========== SwordEffectsManager.cpp - Update() 添加详细调试 ==========

void SwordEffectsManager::Update(float deltaTime) {
 

    if (!m_EffectsEnabled) {
        static int disabledCounter = 0;
        if (++disabledCounter % 60 == 0) {
            printf("    Effects are DISABLED!\n");
        }
        return;
    }

    UpdateTrailEffect();
    UpdateParticleEffects();
}
void SwordEffectsManager::EnableTrailEffect(bool enable) {
    m_TrailEnabled = enable;

    if (m_SwordTrail && m_EffectsEnabled) {
        m_SwordTrail->SetEnabled(enable);
    }
}

void SwordEffectsManager::TriggerHitEffect(const Vector3& position, const std::string& attackType) {
    if (!m_HitParticle || !m_EffectsEnabled) return;

    // 获取攻击类型对应的特效配置
    HitEffectConfig config = GetHitEffectConfig(attackType);

    // 直接使用新的爆发特效
    m_HitParticle->TriggerImpactBurst(position, config.color);


    // === 五行元素爆发效果 ===
    if (m_WuXingAura.isActive && m_SwordAuraRenderer) {
        m_SwordAuraRenderer->TriggerBurst();
    }

    // 播放命中音效
    PlayHitSound();
}
void SwordEffectsManager::StartAttackAura(const std::string& attackType) {
    if (m_SwordTrail) {
        m_SwordTrail->ClearTrail();
    }

    if (!m_AttackAura || !m_EffectsEnabled) return;
    m_AttackAuraActive = true;

    XMFLOAT4 auraColor = GetAttackAuraColor(attackType);

    if (m_Sword) {
        Vector3 swordPos = m_Sword->GetPosition();
        m_AttackAura->TriggerImpactBurst(swordPos, auraColor);
    }
}

void SwordEffectsManager::StopAttackAura() {
    m_AttackAuraActive = false;
}

void SwordEffectsManager::SetSpinEffect(bool enable) {
    m_SpinEffectActive = enable;

    if (m_SpinEffect && m_EffectsEnabled && enable) {
        Vector3 swordPos = m_Sword ? m_Sword->GetPosition() : Vector3::Zero();

        XMFLOAT4 spinColor = XMFLOAT4(0.3f, 0.8f, 1.0f, 1.0f);
        m_SpinEffect->TriggerImpactBurst(swordPos, spinColor);
    }
}


void SwordEffectsManager::PlayAttackSound(const std::string& attackType) {
    if (!m_AttackSE || !m_EffectsEnabled) return;
    // m_AttackSE->Play();

}

void SwordEffectsManager::PlayFlyingSound(bool enable) {
    if (!m_FlyingSE || !m_EffectsEnabled) return;

    if (enable) {
        // m_FlyingSE->Play();
    }
    else {
        // m_FlyingSE->Stop();
    }
}

void SwordEffectsManager::PlayHitSound() {
    if (m_HitSE && m_EffectsEnabled) {
        // m_HitSE->Play();
    }
}

void SwordEffectsManager::SetTrailProperties(float length, float width, float fadeTime) {
    m_TrailLength = length;
    m_TrailWidth = width;
    m_TrailFadeTime = fadeTime;

    if (m_SwordTrail) {
        m_SwordTrail->SetTrailProperties(length, width, fadeTime);
    }
}

void SwordEffectsManager::Burst() {
    if (m_HitParticle && m_EffectsEnabled) {
        Vector3 swordPos = m_Sword ? m_Sword->GetPosition() : Vector3::Zero();
        m_HitParticle->SetSpawnPosition(swordPos);
    }
}


// ========== SwordEffectsManager.cpp - InitializeTrailEffect() 完整调试 ==========

void SwordEffectsManager::InitializeTrailEffect() {

    // 检查 Scene 是否存在
    Scene* scene = Manager::GetScene();
    if (!scene) {
        return;
    }

    m_SwordTrail = Manager::GetScene()->AddGameObject<SwordTrail>(1);

    if (m_SwordTrail) {
        printf("       SwordTrail created: %p\n", m_SwordTrail);

        printf("      -> Setting trail properties (%.2f, %.2f, %.2f)...\n",
            m_TrailLength, m_TrailWidth, m_TrailFadeTime);
        m_SwordTrail->SetTrailProperties(m_TrailLength, m_TrailWidth, m_TrailFadeTime);

        printf("      -> Enabling trail...\n");
        m_SwordTrail->SetEnabled(true);

        printf("       SwordTrail initialized successfully!\n");
    }
    else {
        printf("      Failed to create SwordTrail object!\n");
    }

}
void SwordEffectsManager::InitializeParticleEffects() {
    m_HitParticle = Manager::GetScene()->AddGameObject<Particle>(1);
    if (m_HitParticle) {
        m_HitParticle->SetParticleColor(XMFLOAT4(1.0f, 1.0f, 0.0f, 1.0f)); // 默认黄色
    }

    // 创建攻击光环特效
    m_AttackAura = Manager::GetScene()->AddGameObject<Particle>(1);
    if (m_AttackAura) {
        m_AttackAura->SetParticleColor(XMFLOAT4(0.8f, 0.3f, 1.0f, 0.7f)); // 默认紫色
    }

    // 创建旋转特效
    m_SpinEffect = Manager::GetScene()->AddGameObject<Particle>(1);
    if (m_SpinEffect) {
        m_SpinEffect->SetParticleColor(XMFLOAT4(0.3f, 0.8f, 1.0f, 0.8f)); // 默认青色
    }
}

void SwordEffectsManager::InitializeAudioEffects() {

    m_AttackSE = new Audio();
    m_FlyingSE = new Audio();
    m_HitSE = new Audio();

    // 加载音效文件
    LoadAudioFiles();

}

void SwordEffectsManager::InitializeHitEffectConfigs() {

    m_HitEffectConfigs[0] = {
        XMFLOAT4(1.0f, 0.8f, 0.2f, 1.0f), 
        15, 0.8f, false
    };

    m_HitEffectConfigs[1] = {
        XMFLOAT4(1.0f, 0.6f, 0.0f, 1.0f),  
        20, 1.0f, false
    };

    m_HitEffectConfigs[2] = {
        XMFLOAT4(0.3f, 0.8f, 1.0f, 1.0f), 
        25, 1.2f, false
    };

    m_HitEffectConfigs[3] = {
        XMFLOAT4(1.0f, 0.2f, 0.2f, 1.0f), 
        35, 2.0f, false
    };

    m_HitEffectConfigs[4] = {
        XMFLOAT4(0.8f, 0.2f, 1.0f, 1.0f),  
        50, 3.0f, true  
    };

    m_HitEffectConfigs[5] = {
        XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),  
        10, 0.5f, true 
    };
}



void SwordEffectsManager::UpdateTrailEffect() {

    if (!m_SwordTrail) {
            printf("      m_SwordTrail is NULL!\n");
        return;
    }

    if (!m_TrailEnabled) {
            printf("       Trail is disabled!\n");
        return;
    }

    if (!m_Sword) {
            printf("       m_Sword is NULL!\n");
        return;
    }

    // 更新剑尖位置

    Vector3 swordTipPos = CalculateSwordTipPosition();


    m_SwordTrail->UpdateSwordPosition(swordTipPos);

    // 根据飞剑状态决定是否显示
    SwordState swordState = m_Sword->GetSwordState();
    bool shouldShowTrail = (swordState == SwordState::Attacking ||
        swordState == SwordState::Preparing ||
        swordState == SwordState::Following ||
        swordState == SwordState::Returning);


    m_SwordTrail->SetEnabled(shouldShowTrail && m_TrailEnabled);
}

void SwordEffectsManager::UpdateParticleEffects() {
    if (!m_Sword) return;

    Vector3 swordPos = m_Sword->GetPosition();

    // 更新攻击光环位置
    if (m_AttackAura && m_AttackAuraActive) {
        m_AttackAura->SetSpawnPosition(swordPos);
    }

    // 更新旋转特效位置
    if (m_SpinEffect && m_SpinEffectActive) {
        m_SpinEffect->SetSpawnPosition(swordPos);
    }
}


Vector3 SwordEffectsManager::CalculateSwordTipPosition() const {
    if (!m_Sword) return Vector3::Zero();

    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordRotation = m_Sword->GetRotation();


    float swordLength = 1.5f;

    Vector3 tipDirection = Vector3(
        sinf(swordRotation.y) * cosf(swordRotation.x),
        -sinf(swordRotation.x),
        cosf(swordRotation.y) * cosf(swordRotation.x)
    );

    Vector3 baseTip = swordPos + tipDirection * swordLength;

    // 精细调整偏移
    const float xOffset = -1.07f;
    const float yOffset = 0.00f;
    const float zOffset = -1.47f;

    Vector3 swordRight = Vector3(cosf(swordRotation.y), 0.0f, -sinf(swordRotation.y));
    Vector3 swordUp = Vector3(0.0f, 1.0f, 0.0f);
    Vector3 swordForward = Vector3(sinf(swordRotation.y), 0.0f, cosf(swordRotation.y));

    Vector3 totalOffset = swordRight * xOffset +
        swordUp * yOffset +
        swordForward * zOffset;

    Vector3 finalTip = baseTip + totalOffset;


    return finalTip;
}
SwordEffectsManager::HitEffectConfig SwordEffectsManager::GetHitEffectConfig(const std::string& attackType) const {
    if (attackType == "thrust") {
        return m_HitEffectConfigs[0];
    }
    else if (attackType == "thrust2") {
        return m_HitEffectConfigs[1];
    }
    else if (attackType == "uppercut") {
        return m_HitEffectConfigs[2];
    }
    else if (attackType == "sweep") {
        return m_HitEffectConfigs[3];
    }
    else if (attackType == "circle_sweep") {
        return m_HitEffectConfigs[4];
    }
    else if (attackType == "barrage_strike") {
        return m_HitEffectConfigs[5];
    }
    else {
        // 默认配置
        return m_HitEffectConfigs[0];
    }
}

XMFLOAT4 SwordEffectsManager::GetAttackAuraColor(const std::string& attackType) const {
    if (attackType == "thrust" || attackType == "thrust2") {
        return XMFLOAT4(1.0f, 0.8f, 0.2f, 0.7f); // 金黄色
    }
    else if (attackType == "uppercut") {
        return XMFLOAT4(0.3f, 0.8f, 1.0f, 0.8f); // 青色
    }
    else if (attackType == "sweep") {
        return XMFLOAT4(1.0f, 0.2f, 0.2f, 0.7f); // 红色
    }
    else if (attackType == "circle_sweep") {
        return XMFLOAT4(0.8f, 0.2f, 1.0f, 0.8f); // 紫色
    }
    else if (attackType == "barrage_strike") {
        return XMFLOAT4(1.0f, 1.0f, 1.0f, 0.9f); // 白色
    }
    else {
        return XMFLOAT4(0.8f, 0.8f, 0.8f, 0.7f); // 默认灰色
    }
}

void SwordEffectsManager::LoadAudioFiles() {
    if (m_AttackSE) {
        // m_AttackSE->Load("asset\\audio\\sword_attack.wav");
    }

    if (m_FlyingSE) {
        // m_FlyingSE->Load("asset\\audio\\sword_fly.wav");
    }

    if (m_HitSE) {
        // m_HitSE->Load("asset\\audio\\sword_hit.wav");
    }
}

void SwordEffectsManager::CleanupEffects() {
    printf("          -> CleanupEffects start\n");

    try {
        // 清理剑尾轨迹
        if (m_SwordTrail) {
            printf("            -> Cleaning SwordTrail\n");
            m_SwordTrail->SetDestroy();
            m_SwordTrail = nullptr;
        }

        if (m_HitParticle) {
            printf("            -> Skipping HitParticle complex cleanup\n");
            m_HitParticle = nullptr;  // 直接置空，不调用SetDestroy()
        }

        if (m_AttackAura) {
            printf("            -> Cleaning AttackAura\n");
            m_AttackAura = nullptr;  // 同样跳过SetDestroy()
        }

        if (m_SpinEffect) {
            printf("            -> Cleaning SpinEffect\n");
            m_SpinEffect = nullptr;  // 同样跳过SetDestroy()
        }

        // 清理五行光环渲染器
        if (m_SwordAuraRenderer) {
            printf("            -> Cleaning SwordAuraRenderer\n");
            m_SwordAuraRenderer = nullptr;  // 同样跳过SetDestroy()
        }

    }
    catch (...) {
        printf("            -> Exception in CleanupEffects\n");
    }

    printf("          -> CleanupEffects complete\n");
}
void SwordEffectsManager::CleanupAudioEffects() {
    printf("          -> CleanupAudioEffects start\n");

    try {
        if (m_AttackSE) {
            printf("            -> Cleaning AttackSE\n");
            // m_AttackSE->Uninit(); 
            delete m_AttackSE;
            m_AttackSE = nullptr;
        }

        if (m_FlyingSE) {
            printf("            -> Cleaning FlyingSE\n");
            // m_FlyingSE->Uninit();  
            delete m_FlyingSE;
            m_FlyingSE = nullptr;
        }

        if (m_HitSE) {
            printf("            -> Cleaning HitSE\n");
            // m_HitSE->Uninit();     
            delete m_HitSE;
            m_HitSE = nullptr;
        }

    }
    catch (...) {
        printf("            -> Exception in CleanupAudioEffects\n");
    }

    printf("          -> CleanupAudioEffects complete\n");
}
void SwordEffectsManager::InitializeWuXingSystem() {
    m_SwordAuraRenderer = Manager::GetScene()->AddGameObject<SwordAuraRenderer>(1);

    if (m_SwordAuraRenderer) {
        m_SwordAuraRenderer->SetSword(m_Sword);  
    }

}



void SwordEffectsManager::SetWuXingElement(WuXingElement element) {
    m_WuXingAura.currentElement = element;
    if (m_SwordAuraRenderer) {
        m_SwordAuraRenderer->SetWuXingElement(element);
    }
}

void SwordEffectsManager::SetWuXingActive(bool active) {
    m_WuXingAura.isActive = active;
    if (m_SwordAuraRenderer) {
        m_SwordAuraRenderer->SetActive(active);
    }
}

void SwordEffectsManager::SetWuXingIntensity(float intensity) {
    if (intensity < 0.0f) {
        m_WuXingAura.intensity = 0.0f;
    }
    else if (intensity > 1.0f) {
        m_WuXingAura.intensity = 1.0f;
    }
    else {
        m_WuXingAura.intensity = intensity;
    }
}

void SwordEffectsManager::TriggerWuXingBurst() {
    if (m_SwordAuraRenderer) {
        m_SwordAuraRenderer->TriggerBurst();
    
    }
}



float SwordEffectsManager::GetWuXingSpawnRate(WuXingElement element) {
    switch (element) {
    case WuXingElement::METAL:  return 0.08f;  // 金属稳重
    case WuXingElement::WOOD:   return 0.06f;  // 木系生机
    case WuXingElement::WATER:  return 0.05f;  // 水流连绵
    case WuXingElement::FIRE:   return 0.03f;  // 火焰活跃
    case WuXingElement::EARTH:  return 0.10f;  // 土系厚重
    default: return 0.06f;
    }
}
