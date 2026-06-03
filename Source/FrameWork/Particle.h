#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

class Particle : public GameObject
{
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_Texture;

    enum class ParticleMode {
        Default,
        RadialBurst,
        ImpactFlash,
        Snowfall,         
        Ripple,           
        GoldenRipple,      
        SwordTrail         
    };

    struct PARTICLE
    {
        bool Enable;
        int Life;
        int MaxLife;
        Vector3 position;
        Vector3 Velocity;
        XMFLOAT4 Color;
        float Size;       
        float SizeVel;    
        float BaseSpeed;   
    };

    static const int PARTICLE_MAX = 10000;
    PARTICLE m_particle[PARTICLE_MAX];

    Vector3 m_SpawnPosition;
    bool m_ShouldSpawn;
    XMFLOAT4 m_BaseColor;
    bool m_RainbowMode;
    ParticleMode m_CurrentMode;

    class TitleBackground* m_BackgroundRef; 
    // 爆发参数
    Vector3 m_BurstCenter;
    float m_BurstForce;
    float m_InitialSize;
    float m_MaxSize;

    // 雪花参数
    float m_SnowSpawnRate;     // 生成速率
    int m_SnowSpawnCounter;    // 生成计数器
    XMFLOAT2 m_SnowSpawnArea;  // 生成区域 (width, height)

    //排斥力参数
    Vector3 m_RepulsionCenter; // 排斥中心点
    float m_RepulsionRadius;   // 排斥半径
    float m_RepulsionForce;    // 排斥力强度
    bool m_RepulsionActive;    // 是否启用排斥

    //波纹参数
    float m_RippleRadius;      // 当前波纹半径
    float m_RippleSpeed;       // 波纹扩散速度
    float m_RippleWidth;       // 波纹宽度
    bool IsInViewport(Vector3 pos);
public:
    void Init();
    void Draw();
    void Update();
    void Release();

    void SetSpawnPosition(Vector3 pos) {
        m_SpawnPosition = pos;
        m_ShouldSpawn = true;
    }
    void SetParticleColor(XMFLOAT4 baseColor) {
        m_BaseColor = baseColor;
        m_RainbowMode = false;
    }
    void SetRainbowMode(bool rainbow) {
        m_RainbowMode = rainbow;
    }
    void SetParticleMode(ParticleMode mode) {
        m_CurrentMode = mode;
    }
    void SetBurstParameters(const Vector3& center, float force,
        float initialSize = 0.1f, float maxSize = 1.0f);
    void TriggerImpactBurst(const Vector3& position,
        const XMFLOAT4& color = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));

    //雪花控制接口
    void StartSnowfall(float spawnRate = 3.0f,
        XMFLOAT2 area = XMFLOAT2(30.0f, 20.0f));
    void StopSnowfall();

    //排斥力接口 
    void SetRepulsion(const Vector3& center, float radius, float force);
    void DisableRepulsion();

    // 波纹接口
    void TriggerRipple(const Vector3& center,
        const XMFLOAT4& color = XMFLOAT4(0.5f, 0.8f, 1.0f, 1.0f),
        bool isGolden = false);

    // 轨迹接口
    void AddTrailParticle(const Vector3& position, const XMFLOAT4& color);
    void SetBackgroundRef(class TitleBackground* bg);
private:
    void SpawnDefaultParticles();
    void SpawnRadialBurstParticles();
    void SpawnImpactFlashParticles();
    void SpawnSnowflakeParticles();
    void SpawnRippleParticles();
    void SpawnGoldenRippleParticles();
    void SpawnTrailParticle(const Vector3& pos);

    void UpdateParticleByMode(int index);

    //物理计算
    void ApplyRepulsion(int index);
};