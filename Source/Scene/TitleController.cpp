// titleController.cpp
#include "FrameWork\main.h"
#include "TitleController.h"
#include "FrameWork\particle.h"
#include "Sword\SwordCursor.h"
#include "FrameWork\input.h"
#include "FrameWork\manager.h"
#include "Scene\scene.h"
#include "FrameWork\game.h"
#include "StoryScene.h"
#include <cmath>
#include "TitleBackGround.h"

void TitleController::Init() {

    m_LastMousePos = Vector3(0.0f, 0.0f, 0.0f);
    m_MouseMoved = false;
    m_IsHoveringButton = false;

    // 默认按钮位置
    m_ButtonPosition = Vector3(0.0f, 0.0f, 0.0f);
    m_ButtonSize = Vector3(0.0f, 0.0f, 0.0f);

    TitleBackground* m_Background = Manager::GetScene()->GetGameObject<TitleBackground>();

    auto particles = Manager::GetScene()->GetGameObjects<Particle>();
    if (particles.size() >= 2) {
        m_SnowParticle = particles[0];
        m_EffectParticle = particles[1];
    }

    m_SwordCursor = Manager::GetScene()->GetSwordCursor();


    if (m_SnowParticle && m_Background) {
        m_SnowParticle->SetBackgroundRef(m_Background);
    }

    if (m_SnowParticle) {
        m_SnowParticle->StartSnowfall(3.0f, XMFLOAT2(30.0f, 20.0f));
    }

}

void TitleController::Update() {
  

    POINT mouseScreen = Input::GetMousePosition();

    bool wasHovering = m_IsHoveringButton;
    m_IsHoveringButton = IsMouseOverButton((float)mouseScreen.x, (float)mouseScreen.y);

    if (m_IsHoveringButton != wasHovering) {

        if (m_SwordCursor) {
            m_SwordCursor->SetHovering(m_IsHoveringButton);
        }
    }

    Vector3 mouseWorld;
    mouseWorld.x = ((float)mouseScreen.x / SCREEN_WIDTH - 0.5f) * 20.0f;
    mouseWorld.y = (0.5f - (float)mouseScreen.y / SCREEN_HEIGHT) * 15.0f;
    mouseWorld.z = 0.0f;

    m_MouseMoved = (mouseWorld - m_LastMousePos).length() > 0.01f;

   

    m_LastMousePos = mouseWorld;

    // ==================== 鼠标点击处理 ====================
    if (Input::GetMouseTrigger(0)) {
        if (m_IsHoveringButton) {
      
            Manager::SetScene<StoryScene>();
        }
        else {


            if (m_SnowParticle) {
                m_SnowParticle->SetRepulsion(mouseWorld, 5.0f, 0.3f);
            }
        }
    }
}

void TitleController::Draw() {
    // 不需要绘制
}

void TitleController::Release() {
    /*if (m_SnowParticle) {
        m_SnowParticle->StopSnowfall();
    }*/
}

void TitleController::SetButtonBounds(const Vector3& center, const Vector3& size) {
    m_ButtonPosition = center;
    m_ButtonSize = size;
}

bool TitleController::IsMouseOverButton(float mouseX, float mouseY) {
    // 计算按钮的边界（屏幕坐标）
    float halfWidth = m_ButtonSize.x * 0.5f;
    float halfHeight = m_ButtonSize.y * 0.5f;

    float left = m_ButtonPosition.x - halfWidth;
    float right = m_ButtonPosition.x + halfWidth;
    float top = m_ButtonPosition.y - halfHeight;
    float bottom = m_ButtonPosition.y + halfHeight;

    // 检测鼠标是否在按钮范围内
    bool isInside = (mouseX >= left && mouseX <= right &&
        mouseY >= top && mouseY <= bottom);

 

    return isInside;
}