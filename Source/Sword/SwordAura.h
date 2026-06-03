// ========== SwordAuraRenderer.h ==========
// 五行剣気レンダリングシステム
// 中国五行思想（金・木・水・火・土）に基づく剣気エフェクトを描画する。
// 各属性固有の色彩とパーティクルパターンを生成し、螺旋状に配置する。
// 飛剣の周囲に視覚的なオーラを表現し、属性の切り替えとバースト効果に対応。
#pragma once
#include "FrameWork\gameObject.h"
#include "FrameWork\vector3.h"
#include <d3d11.h>
#include <DirectXMath.h>
#include <vector>

using namespace DirectX;

enum class WuXingElement {
    METAL = 0, WOOD = 1, WATER = 2, FIRE = 3, EARTH = 4
};

struct AuraParticle {
    Vector3 position;
    XMFLOAT4 color;
    float size;
    float life;
    float maxLife;

    float lengthRatio;    
    float spiralAngle;   
    float radius;       
    int particleID;     
};

class FlyingSword;

class SwordAuraRenderer : public GameObject {
public:
    SwordAuraRenderer(FlyingSword* sword);
    SwordAuraRenderer();
    ~SwordAuraRenderer();
    // GameObject接口
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    //控制接口
    void SetWuXingElement(WuXingElement element);
    void SetActive(bool active);
    void SetIntensity(float intensity);
    void TriggerBurst();
    void SetSword(FlyingSword* sword) { m_Sword = sword; }
private:
    FlyingSword* m_Sword;

    
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11BlendState* m_BlendState;

    std::vector<AuraParticle> m_AuraParticles;
    int m_MaxParticles;

    bool m_IsActive;
    WuXingElement m_CurrentElement;
    float m_Intensity;
    float m_UpdateTimer;
    float m_SpiralSpeed;
    XMFLOAT4 m_ElementColor;

private:
    void CreateRenderingResources();
    void UpdateAuraParticles(float deltaTime);
    void GenerateAuraParticles();
    void UpdateVertexBuffer();

    Vector3 CalculateSwordLocalCoordinates();
    Vector3 GetSwordForward() const;
    Vector3 GetSwordRight() const;
    Vector3 GetSwordUp() const;

    void GenerateMetalAura();     // 金 
    void GenerateWoodAura();      // 木 
    void GenerateWaterAura();     // 水 
    void GenerateFireAura();      // 火
    void GenerateEarthAura();     // 土 


    XMFLOAT4 GetElementColor(WuXingElement element);
    float GetElementSpiralSpeed(WuXingElement element);
};