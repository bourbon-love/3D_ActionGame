// ========== ItemSlot.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

enum class ItemColor {
    RED = 0,     // 红色葫芦 - 生命药水
    BLUE = 1,    // 蓝色葫芦 - 能量药水
    GREEN = 2,   // 绿色葫芦 - 解毒药
    YELLOW = 3   // 黄色葫芦 - 增益药
};

class ItemSlot : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    // 设置葫芦类型
    void SetItemColor(ItemColor color);

    // 设置屏幕位置（左下角为基准）
    void SetScreenPosition(float x, float y);

    // 设置大小
    void SetSize(float size);

    // 设置数量显示
    void SetCount(int count);
    // 设置选中状态
    void SetSelected(bool selected);

    // 显示/隐藏
    void SetVisible(bool visible) { m_Visible = visible; }
    bool IsVisible() const { return m_Visible; }
    int GetCount() const {
        return m_Count;
    }
private:
    void UpdateVertices();

    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_Texture;

    ItemColor m_Color;
    float m_ScreenX;
    float m_ScreenY;
    float m_Size;
    int m_Count;
    bool m_Selected;
    bool m_Visible;

    // 纹理UV坐标（2x2布局）
    static constexpr float UV_SIZE = 0.5f;  // 每个葫芦占纹理的50%
};