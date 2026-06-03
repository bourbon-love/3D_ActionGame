// ========== ElementIcon.h ==========
#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include "FrameWork\gameObject.h"
using namespace DirectX;

enum class ElementType {
    METAL = 0,   // 金 - 左上
    WOOD = 1,    // 木 - 中上
    WATER = 2,   // 水 - 右上
    FIRE = 3,    // 火 - 左下
    EARTH = 4    // 土 - 右下
};

class ElementIcon : public GameObject
{
public:
    void Init() override;
    void Draw() override;
    void Update() override;
    void Release() override;

    // 设置元素类型
    void SetElementType(ElementType type);

    // 设置屏幕位置（右下角为基准）
    void SetScreenPosition(float x, float y);

    // 设置大小
    void SetSize(float size);

    // 设置激活状态（当前武器元素）
    void SetActive(bool active);

    // 显示/隐藏
    void SetVisible(bool visible) { m_Visible = visible; }
    bool IsVisible() const { return m_Visible; }

    ElementType GetElementType() const { return m_Type; }
    bool GetActive() const { return m_Active; }
private:
    void UpdateVertices();

    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11ShaderResourceView* m_Texture;

    ElementType m_Type;
    float m_ScreenX;
    float m_ScreenY;
    float m_Size;
    bool m_Active;
    bool m_Visible;

    // 纹理UV坐标（2x3布局，但只用5个）
    // [金][木][水]
    // [火][土]
    static constexpr float UV_WIDTH = 1.0f / 3.0f;   // 每个宽度33.3%
    static constexpr float UV_HEIGHT = 1.0f / 2.0f;  // 每个高度50%
    static constexpr float UV_OFFSET_X = 1.0f / 6.0f;
};