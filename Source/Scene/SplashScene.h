#pragma once
#include "Scene\scene.h"

class SplashScene : public Scene {
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11ShaderResourceView* m_Texture;

    float m_Duration;   // 显示时长
    float m_Timer;      // 计时器
    float m_Alpha;      // 透明度
    bool m_FadingIn;    // 是否正在淡入
    bool m_FadingOut;   // 是否正在淡出
    bool m_Completed;   // 是否已完成

public:
    SplashScene(const char* texturePath, float duration);
    void Init() override;
    void Uninit() override;
    void Update() override;
    void Draw() override;
};