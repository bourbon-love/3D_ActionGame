#include "bullet.h"
#include "Enemy\enemy.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\player.h"
#include "FrameWork\manager.h"
#include "FrameWork\polygon.h"
#include "FrameWork\modelRenderer.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"
#include <vector>
#include "FrameWork\explosion.h"
#include "FrameWork\game.h"
#include "Scene\scene.h"
#include "UI\score.h"
#include "FrameWork\particle.h"
#include <cmath>

void Bullet::Init() {
    m_ModelRenderer = new ModelRenderer();
    m_ModelRenderer->Load("asset\\model\\sword_5.obj"); 

    // 着色器读取
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

    m_BulletType = BulletType::Normal;

    // 初始化飞剑参数
    m_Direction = Vector3(0.0f, 0.0f, 1.0f);
    m_Speed = 12.0f;
    m_IsSpinning = true;
    m_SpinSpeed = Vector3(0.0f, 8.0f, 2.0f);  // Y轴主要旋转，Z轴轻微旋转
    m_LifeTimer = 0.0f;
    m_MaxLifeTime = 8.0f;  // 8秒后自动销毁

    // 设置飞剑的基础旋转（竖直状态）
    m_Rotation = Vector3(XM_PI / 2, 0.0f, 0.0f);  
    m_Scale = Vector3(0.5f, 0.5f, 0.5f);

}

void Bullet::Draw() {
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 计算变换矩阵
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);

    // 飞剑的旋转：先应用基础旋转，再应用飞行朝向
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);

    world = scale * rot * trans;
    Renderer::SetWorldMatrix(world);

    m_ModelRenderer->Draw();
}

void Bullet::Update()
{
    float deltaTime = 0.016f;  // 假设60FPS
    m_LifeTimer += deltaTime;

    // 根据子弹类型更新
    if (m_BulletType == BulletType::Normal)
    {
        UpdateSwordMovement();
        UpdateSwordRotation();
    }
    else if (m_BulletType == BulletType::Homing)
    {
        // 追踪逻辑
        auto enemies = Manager::GetScene()->GetGameObjects<Enemy>();
        if (!enemies.empty())
        {
            Enemy* nearestEnemy = nullptr;
            float minDistance = FLT_MAX;

            for (auto enemy : enemies)
            {
                float distance = (enemy->GetPosition() - m_Position).length();
                if (distance < minDistance)
                {
                    minDistance = distance;
                    nearestEnemy = enemy;
                }
            }

            if (nearestEnemy)
            {
                m_TargetPositon = nearestEnemy->GetPosition();
            }
        }

        // 埃尔米特曲线移动
        m_Time += 0.01f;
        float i = m_Time;

        m_Position = m_StartPositon * (2.0f * i * i * i - 3.0f * i * i + 1.0f)
            + m_TargetPositon * (-2.0f * i * i * i + 3.0f * i * i)
            + m_StartVector * (i * i * i - 2.0f * i * i + i)
            + m_TargetVector * (i * i * i - i * i);

        // 追踪状态下也要更新旋转
        UpdateSwordRotation();
    }

    // 生存时间检查（替代原来的距离检查）
    if (m_LifeTimer > m_MaxLifeTime)
    {
        SetDestroy();
        return;
    }

    // 碰撞检测逻辑保持不变
    auto enemies = Manager::GetScene()->GetGameObjects<Enemy>();
    for (auto enemy : enemies)
    {
        Vector3 d = enemy->GetPosition() - m_Position;
        float lenght = d.length();
        if (lenght < 2.0f)
        {
            Vector3 hitPosition = enemy->GetPosition() + Vector3(0.0f, 1.0f, 0.0f);

            Particle* particleSystem = Manager::GetScene()->GetGameObject<Particle>();
            if (particleSystem) {
                if (m_BulletType == BulletType::Homing)
                {
                    // 追踪弹使用蓝白色爆发特效
                    particleSystem->TriggerImpactBurst(hitPosition, XMFLOAT4(0.7f, 0.9f, 1.0f, 1.0f));
                }
                else
                {
                    // 普通弹使用金色爆发特效
                    particleSystem->TriggerImpactBurst(hitPosition, XMFLOAT4(1.0f, 0.8f, 0.2f, 1.0f));
                }
            }

            enemy->TakeDamage(50);
            SetDestroy();

            Score* score = Manager::GetScene()->GetGameObject<Score>();
            score->Add(1);
            break;
        }
    }
}

void Bullet::Release() {
    delete m_ModelRenderer;
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
}


void Bullet::LaunchSword(Vector3 startPos, Vector3 direction, float speed) {
    m_Position = startPos;
    m_Direction = direction;
    m_Direction.normalize();
    m_Speed = speed;
    m_BulletType = BulletType::Normal;

    // 计算初始朝向
    Vector3 swordRotation = CalculateSwordRotation(m_Direction);
    m_Rotation = swordRotation;

    // 设置初始速度
    m_Velocity = m_Direction * m_Speed;

}

void Bullet::UpdateSwordMovement() {
    // 直线飞行
    Vector3 movement = m_Direction * m_Speed * 0.016f;
    m_Position += movement;
}

void Bullet::UpdateSwordRotation() {
    if (!m_IsSpinning) return;

    // 保持飞行朝向的同时添加自旋
    Vector3 baseRotation = CalculateSwordRotation(m_Direction);

    // 自旋效果
    static float spinTimer = 0.0f;
    spinTimer += 0.016f;

    m_Rotation.x = baseRotation.x;
    m_Rotation.y = baseRotation.y; 
    m_Rotation.z = baseRotation.z + sinf(spinTimer * 3.0f) * 0.01f; 
    // 保持Y轴旋转在合理范围内
    if (m_Rotation.y > XM_2PI) m_Rotation.y -= XM_2PI;
    if (m_Rotation.y < 0) m_Rotation.y += XM_2PI;
}

Vector3 Bullet::CalculateSwordRotation(const Vector3& direction) {
    Vector3 normalizedDir = direction;
    normalizedDir.normalize();

    // 计算飞剑应该指向的角度
    float yaw = atan2f(normalizedDir.x, normalizedDir.z)+XM_PI/2;
    float pitch = atan2f(-normalizedDir.y, sqrtf(normalizedDir.x * normalizedDir.x + normalizedDir.z * normalizedDir.z));

    // 飞剑的基础姿态：竖直向上 + 飞行朝向
    Vector3 rotation;
    rotation.x = XM_PI / 2 + pitch;  // 基础竖直 + 俯仰角
    rotation.y = yaw;                // 偏航角
    rotation.z = 0.0f;               // 翻滚角

    return rotation;
}