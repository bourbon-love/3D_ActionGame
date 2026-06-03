#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <functional>

using namespace DirectX;

class FadeManager {
public:
    enum class FadeState {
        NONE = 0,
        FADE_IN = 1,
        FADE_OUT = 2,
        FADE_OUT_IN = 3
    };

private:
    enum class FadePhase {
        NONE,
        FADING_OUT,
        MIDDLE_DELAY,
        FADING_IN
    };

    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11PixelShader* m_PixelShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11RasterizerState* m_RasterizerState;

    FadeState m_State;
    FadePhase m_CurrentPhase;  
    float m_Alpha;
    float m_FadeSpeed;
    float m_MiddleDelay;
    float m_MiddleTimer;

    std::function<void()> m_OnFadeOutComplete;
    std::function<void()> m_OnFadeComplete;

public:
    void Init();
    void Update();
    void Draw();
    void Release();

    void StartFadeIn(float speed = 1.0f);
    void StartFadeOut(float speed = 1.0f, std::function<void()> onComplete = nullptr);
    void StartFadeOutIn(float speed, float middleDelay,
        std::function<void()> onMiddle,
        std::function<void()> onComplete);

    bool IsFading() const { return m_State != FadeState::NONE; }
    FadeState GetState() const { return m_State; }
    float GetAlpha() const { return m_Alpha; }
};