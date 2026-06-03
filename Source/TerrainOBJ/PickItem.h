#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

enum class PickItemType {
    DIAMOND,
    COIN,
    HEALTH_POTION,
    MANA_POTION
};

class PickItem : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    int GetDiamondTextureIndex();

    // 设置拾取物品类型
    void SetItemType(PickItemType type) { m_ItemType = type; }
    PickItemType GetItemType() const { return m_ItemType; }

    // 设置拾取值
    void SetPickupValue(int value) { m_PickupValue = value; }
    int GetPickupValue() const { return m_PickupValue; }

    bool IsPickedUp() const { return m_IsPickedUp; }
    void SetPickedUp(bool picked) { m_IsPickedUp = picked; }

    void SetLifeTime(float lifeTime) { m_LifeTime = lifeTime; }

private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_Texture;

    float m_AnimationTime;
    float m_RotationSpeed;
    float m_BobSpeed;
    float m_BobHeight;
    float m_PulseSpeed;
    float m_PulseIntensity;

    PickItemType m_ItemType;
    int m_PickupValue;
    bool m_IsPickedUp;
    float m_LifeTime;
    float m_CurrentLifeTime;

    bool m_IsDisappearing;
    float m_DisappearTime;
    float m_DisappearDuration;

    void LoadTexture();
    void UpdateAnimation();
    void UpdateDisappearAnimation();
};