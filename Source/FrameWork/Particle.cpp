// particle_enhanced.cpp
#include "FrameWork\polygon.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\explosion.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"
#include "FrameWork\particle.h"
#include <cmath>
#include  "Scene\TitleBackGround.h"


void Particle::Init() {
    // 顶点缓冲创建
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(-1.0f, 1.0f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(1.0f, 1.0f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-1.0f, -1.0f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(1.0f, -1.0f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = 0;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 纹理
    m_Texture = Texture::Load("asset\\texture\\particle.png");

    // 着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    // 初始化粒子数组
    for (int i = 0; i < PARTICLE_MAX; i++) {
        m_particle[i].Enable = false;
        m_particle[i].Life = 0;
        m_particle[i].MaxLife = 60;
        m_particle[i].Color = XMFLOAT4(0.0f, 1.0f, 1.0f, 1.0f);
        m_particle[i].Size = 0.5f;
        m_particle[i].SizeVel = 0.0f;
        m_particle[i].BaseSpeed = 0.0f;
    }

    m_Scale = Vector3(0.5f, 0.5f, 0.5f);
    m_ShouldSpawn = false;
    m_SpawnPosition = Vector3(0.0f, 0.0f, 0.0f);
    m_BaseColor = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    m_RainbowMode = false;
    m_CurrentMode = ParticleMode::Default;

    m_BurstCenter = Vector3(0.0f, 0.0f, 0.0f);
    m_BurstForce = 0.0f;
    m_InitialSize = 0.1f;
    m_MaxSize = 1.0f;

    m_SnowSpawnRate = 0.0f;
    m_SnowSpawnCounter = 0;
    m_SnowSpawnArea = XMFLOAT2(20.0f, 15.0f);

    m_RepulsionCenter = Vector3(0.0f, 0.0f, 0.0f);
    m_RepulsionRadius = 3.0f;
    m_RepulsionForce = 0.2f;
    m_RepulsionActive = false;

    m_RippleRadius = 0.0f;
    m_RippleSpeed = 0.15f;
    m_RippleWidth = 1.5f;
    m_BackgroundRef = nullptr;
}

void Particle::Release() {
    m_InputLayout->Release();
    m_VertexShader->Release();
    m_PixelShader->Release();
    m_VertexBuffer->Release();
}

void Particle::Update() {
    // 按需生成粒子
    if (m_ShouldSpawn) {
        switch (m_CurrentMode) {
        case ParticleMode::RadialBurst:
            SpawnRadialBurstParticles();
            break;
        case ParticleMode::ImpactFlash:
            SpawnImpactFlashParticles();
            break;
        case ParticleMode::Ripple:
            SpawnRippleParticles();
            break;
        case ParticleMode::GoldenRipple:
            SpawnGoldenRippleParticles();
            break;
        default:
            SpawnDefaultParticles();
            break;
        }
        m_ShouldSpawn = false;
    }

    // 持续生成雪花
    if (m_CurrentMode == ParticleMode::Snowfall && m_SnowSpawnRate > 0.0f) {
        m_SnowSpawnCounter++;
        if (m_SnowSpawnCounter >= (int)(60.0f / m_SnowSpawnRate)) {
            SpawnSnowflakeParticles();
            m_SnowSpawnCounter = 0;
        }
    }

    // 更新所有粒子
    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (m_particle[i].Enable) {
            // 应用排斥力
            if (m_RepulsionActive) {
                ApplyRepulsion(i);
            }

            //在更新前记录旧的Enable状态
            bool wasAlive = m_particle[i].Enable;
            Vector3 oldPosition = m_particle[i].position;

            // 更新粒子（位置、生命值等）
            UpdateParticleByMode(i);

            //  检测雪花消失
            if (wasAlive && !m_particle[i].Enable) {
                // 粒子刚刚消失
                if (m_CurrentMode == ParticleMode::Snowfall && m_BackgroundRef != nullptr) {
                    // 检查是否在屏幕内消失
                    if (IsInViewport(oldPosition)) {
                        if (rand() % 100 < 10) {
                            m_BackgroundRef->AddRipple(
                                oldPosition.x,
                                oldPosition.y,
                                RIPPLE_SNOWFLAKE
                            );
                        }
                    }
                }
            }
        }
    }
}


void Particle::StartSnowfall(float spawnRate, XMFLOAT2 area) {
    m_CurrentMode = ParticleMode::Snowfall;
    m_SnowSpawnRate = spawnRate;
    m_SnowSpawnArea = area;
    m_SnowSpawnCounter = 0;
}

void Particle::StopSnowfall() {
    m_SnowSpawnRate = 0.0f;
}

void Particle::SpawnSnowflakeParticles() {
    int count = 10; // 每次生成5片雪花

    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (!m_particle[i].Enable) {
            m_particle[i].Enable = true;
            m_particle[i].Life = 600 + rand() % 200; // 5-8秒生命
            m_particle[i].MaxLife = m_particle[i].Life;

            // 在屏幕上方随机位置生成
            m_particle[i].position.x = ((float)rand() / RAND_MAX - 0.5f) * m_SnowSpawnArea.x;
            m_particle[i].position.y = 12.0f; // 屏幕上方
            m_particle[i].position.z = ((float)rand() / RAND_MAX - 0.5f) * m_SnowSpawnArea.y;
            //m_particle[i].position.z = -10.0f;

            // 缓慢下落 + 轻微横向漂移
            float baseSpeed = 0.02f + (float)rand() / RAND_MAX * 0.01f;
            m_particle[i].BaseSpeed = baseSpeed;
            m_particle[i].Velocity.x = ((float)rand() / RAND_MAX - 0.5f) * 0.02f;
            m_particle[i].Velocity.y = -baseSpeed;
            m_particle[i].Velocity.z = ((float)rand() / RAND_MAX - 0.5f) * 0.01f;

            // 白色 + 轻微透明
            float alpha = 0.6f + (float)rand() / RAND_MAX * 0.3f;
            m_particle[i].Color = XMFLOAT4(1.0f, 1.0f, 1.0f, alpha);

            // 大小变化
            m_particle[i].Size = 0.3f + (float)rand() / RAND_MAX * 0.4f;
            m_particle[i].SizeVel = 0.0f;

            count--;
            if (count == 0) break;
        }
    }
}

// ==================== 排斥力相关 ====================

void Particle::SetRepulsion(const Vector3& center, float radius, float force) {
    m_RepulsionCenter = center;
    m_RepulsionRadius = radius;
    m_RepulsionForce = force;

    bool wasActive = m_RepulsionActive;
    m_RepulsionActive = true;

}

void Particle::DisableRepulsion() {
    if (m_RepulsionActive) {
    }
    m_RepulsionActive = false;
}


void Particle::ApplyRepulsion(int index) {
    PARTICLE& p = m_particle[index];

    if (m_CurrentMode == ParticleMode::Snowfall) {
        float dx = p.position.x - m_RepulsionCenter.x;
        float dz = p.position.z - m_RepulsionCenter.y;
        float distance = sqrtf(dx * dx + dz * dz);

        static int frameCount = 0;
        static int nearCount = 0;
        static int farCount = 0;

        frameCount++;

        if (distance < m_RepulsionRadius) {
            nearCount++;
        }
        else {
            farCount++;
        }

        if (distance < m_RepulsionRadius && distance > 0.01f) {
            float invDist = 1.0f / distance;
            dx *= invDist;
            dz *= invDist;

            float forceFactor = 1.0f - (distance / m_RepulsionRadius);
            forceFactor *= forceFactor;
            float force = m_RepulsionForce * forceFactor;

            p.Velocity.x += dx * force;
            p.Velocity.z += dz * force;

        }
    }
    else {
        // 其他模式的排斥力（保持不变）
        Vector3 toCenter = p.position - m_RepulsionCenter;
        float distance = toCenter.length();

        if (distance < m_RepulsionRadius && distance > 0.01f) {
            toCenter.normalize();
            float forceFactor = 1.0f - (distance / m_RepulsionRadius);
            forceFactor *= forceFactor;
            float force = m_RepulsionForce * forceFactor;

            p.Velocity += toCenter * force;
        }
    }

   
}

// ====================  波纹相关 ====================

void Particle::TriggerRipple(const Vector3& center, const XMFLOAT4& color, bool isGolden) {
    m_SpawnPosition = center;
    m_BaseColor = color;
    m_CurrentMode = isGolden ? ParticleMode::GoldenRipple : ParticleMode::Ripple;
    m_RippleRadius = 0.0f;
    m_ShouldSpawn = true;
}

void Particle::SpawnRippleParticles() {
    int count = 60; // 波纹粒子数
    float angleStep = XM_2PI / count;

    for (int i = 0; i < PARTICLE_MAX && count > 0; i++) {
        if (!m_particle[i].Enable) {
            m_particle[i].Enable = true;
            m_particle[i].Life = 90; // 1.5秒
            m_particle[i].MaxLife = 90;

            // 圆形排列
            float angle = angleStep * (60 - count);
            m_particle[i].position = m_SpawnPosition;
            m_particle[i].position.x += cosf(angle) * 0.1f;
            m_particle[i].position.z += sinf(angle) * 0.1f;

            // 向外扩散
            m_particle[i].Velocity.x = cosf(angle) * m_RippleSpeed;
            m_particle[i].Velocity.y = 0.0f;
            m_particle[i].Velocity.z = sinf(angle) * m_RippleSpeed;

            // 蓝白色
            m_particle[i].Color = m_BaseColor;
            m_particle[i].Size = 0.2f;
            m_particle[i].SizeVel = 0.01f; // 逐渐变大

            count--;
        }
    }
}

void Particle::SpawnGoldenRippleParticles() {
    int count = 80; // 金色波纹更密集
    float angleStep = XM_2PI / count;

    for (int i = 0; i < PARTICLE_MAX && count > 0; i++) {
        if (!m_particle[i].Enable) {
            m_particle[i].Enable = true;
            m_particle[i].Life = 120; // 2秒
            m_particle[i].MaxLife = 120;

            float angle = angleStep * (80 - count);
            m_particle[i].position = m_SpawnPosition;
            m_particle[i].position.x += cosf(angle) * 0.1f;
            m_particle[i].position.z += sinf(angle) * 0.1f;

            // 更快扩散
            m_particle[i].Velocity.x = cosf(angle) * (m_RippleSpeed * 1.5f);
            m_particle[i].Velocity.y = 0.0f;
            m_particle[i].Velocity.z = sinf(angle) * (m_RippleSpeed * 1.5f);

            // 金色
            float brightness = 0.8f + (float)rand() / RAND_MAX * 0.2f;
            m_particle[i].Color = XMFLOAT4(brightness, brightness * 0.8f, brightness * 0.3f, 1.0f);
            m_particle[i].Size = 0.3f;
            m_particle[i].SizeVel = 0.008f;

            count--;
        }
    }
}


void Particle::AddTrailParticle(const Vector3& position, const XMFLOAT4& color) {
    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (!m_particle[i].Enable) {
            m_particle[i].Enable = true;
            m_particle[i].Life = 30; // 0.5秒
            m_particle[i].MaxLife = 30;
            m_particle[i].position = position;

            // 轻微随机扩散
            m_particle[i].Velocity.x = ((float)rand() / RAND_MAX - 0.5f) * 0.02f;
            m_particle[i].Velocity.y = ((float)rand() / RAND_MAX - 0.5f) * 0.02f;
            m_particle[i].Velocity.z = 0.0f;

            m_particle[i].Color = color;
            m_particle[i].Size = 0.15f + (float)rand() / RAND_MAX * 0.1f;
            m_particle[i].SizeVel = -0.005f; // 逐渐缩小

            break; // 只生成一个
        }
    }
}


void Particle::SpawnDefaultParticles() {
    int count = 50;
    for (int i = 0; i < PARTICLE_MAX; i++)
    {
        if (m_particle[i].Enable == false)
        {
            m_particle[i].Enable = true;
            m_particle[i].Life = 90;
            m_particle[i].MaxLife = 90;
            m_particle[i].position = m_SpawnPosition;
            float angle = (float)rand() / RAND_MAX * 6.28f;
            float speed = 0.05f + (float)rand() / RAND_MAX * 0.1f;
            m_particle[i].Velocity.x = cosf(angle) * speed;
            m_particle[i].Velocity.y = 0.1f + (float)rand() / RAND_MAX * 0.05f;
            m_particle[i].Velocity.z = sinf(angle) * speed;
            m_particle[i].Size = 0.5f;
            m_particle[i].SizeVel = 0.0f;

            if (m_RainbowMode) {
                float hue = (float)rand() / RAND_MAX * 360.0f;
                float saturation = 0.8f + (float)rand() / RAND_MAX * 0.2f;
                float brightness = 0.8f + (float)rand() / RAND_MAX * 0.2f;

                float c = brightness * saturation;
                float x = c * (1.0f - abs(fmod(hue / 60.0f, 2.0f) - 1.0f));
                float m = brightness - c;

                float r, g, b;
                if (hue < 60.0f) { r = c; g = x; b = 0; }
                else if (hue < 120.0f) { r = x; g = c; b = 0; }
                else if (hue < 180.0f) { r = 0; g = c; b = x; }
                else if (hue < 240.0f) { r = 0; g = x; b = c; }
                else if (hue < 300.0f) { r = x; g = 0; b = c; }
                else { r = c; g = 0; b = x; }

                m_particle[i].Color = XMFLOAT4(r + m, g + m, b + m, 1.0f);
            }
            else {
                float r = m_BaseColor.x;
                float g = m_BaseColor.y + (float)rand() / RAND_MAX * 0.3f;
                float b = m_BaseColor.z + (float)rand() / RAND_MAX * 0.2f;
                m_particle[i].Color = XMFLOAT4(r, g, b, 1.0f);
            }
            count--;
            if (count == 0) break;
        }
    }
}

void Particle::SpawnRadialBurstParticles() {
    int count = 30;
    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (!m_particle[i].Enable) {
            m_particle[i].Enable = true;
            m_particle[i].Life = 60;
            m_particle[i].MaxLife = 60;
            m_particle[i].position = m_SpawnPosition;

            float angle = (float)rand() / RAND_MAX * XM_2PI;
            float elevation = (float)rand() / RAND_MAX * XM_PI * 0.5f - XM_PI * 0.25f;
            float speed = m_BurstForce * (0.8f + (float)rand() / RAND_MAX * 0.4f);

            m_particle[i].Velocity.x = cosf(angle) * cosf(elevation) * speed;
            m_particle[i].Velocity.y = sinf(elevation) * speed + 0.02f;
            m_particle[i].Velocity.z = sinf(angle) * cosf(elevation) * speed;

            float brightness = 0.8f + (float)rand() / RAND_MAX * 0.2f;
            m_particle[i].Color = XMFLOAT4(brightness, brightness * 0.9f, brightness * 0.7f, 1.0f);
            m_particle[i].Size = 0.5f;
            m_particle[i].SizeVel = 0.0f;

            count--;
            if (count == 0) break;
        }
    }
}

void Particle::SpawnImpactFlashParticles() {
    SpawnRadialBurstParticles();
}

void Particle::UpdateParticleByMode(int index) {
    PARTICLE& p = m_particle[index];
    float lifeRatio = (float)p.Life / p.MaxLife;

    switch (m_CurrentMode) {
    case ParticleMode::Snowfall:
        // 雪花飘落 + 轻微摆动
        p.position += p.Velocity;
        p.Velocity.x += ((float)rand() / RAND_MAX - 0.5f) * 0.001f; // 随机摆动

        // 透明度随生命衰减
        p.Color.w = lifeRatio * 0.9f;

        // 超出屏幕下方就消失
        if (p.position.y < -2.0f) {
            p.Enable = false;
        }
        break;

    case ParticleMode::Ripple:
    case ParticleMode::GoldenRipple:
        // 波纹扩散
        p.position += p.Velocity;
        p.Velocity *= 0.98f; // 轻微减速

        // 大小增长
        p.Size += p.SizeVel;
        if (p.Size > 1.0f) p.Size = 1.0f;

        // 透明度衰减
        p.Color.w = lifeRatio * lifeRatio;
        break;

    case ParticleMode::SwordTrail:
        // 轨迹粒子
        p.position += p.Velocity;
        p.Size += p.SizeVel;
        if (p.Size < 0.05f) p.Size = 0.05f;

        // 快速淡出
        p.Color.w = lifeRatio * lifeRatio * lifeRatio;
        break;

    case ParticleMode::RadialBurst:
        p.Velocity *= 0.95f;
        p.position += p.Velocity;
        p.Color.w = lifeRatio * lifeRatio;
        break;

    default:
        // 原有默认行为
        p.Velocity += Vector3(0.0f, -0.01f, 0.0f);
        p.position += p.Velocity;

        if (m_RainbowMode) {
            p.Color.w = lifeRatio;
        }
        else {
            p.Color.w = 1.0f;
            p.Color.x = m_BaseColor.x;
            p.Color.y = m_BaseColor.y * (1.0f - lifeRatio);
            p.Color.z = m_BaseColor.z;
        }

        if (p.position.y < 0.0f) {
            p.Velocity.y *= -0.8f;
        }
        break;
    }

    p.Life--;
    if (p.Life <= 0) {
        p.Enable = false;
    }
}

void Particle::Draw() {

    static int frameCount = 0;
    int activeCount = 0;
    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (m_particle[i].Enable) activeCount++;
    }

   


    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    XMMATRIX view = camera->GetViewMatrix();

    // 视图逆矩阵 (Billboard效果)
    XMMATRIX invView = XMMatrixInverse(nullptr, view);
    invView.r[3].m128_f32[0] = 0.0f;
    invView.r[3].m128_f32[1] = 0.0f;
    invView.r[3].m128_f32[2] = 0.0f;

    MATERIAL material{};
    material.Diffuse = { 1.0f, 1.0f, 1.0f, 1.0f };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    Renderer::SetDepthEnable(false);

    for (int i = 0; i < PARTICLE_MAX; i++) {
        if (m_particle[i].Enable) {
            MATERIAL mat{};
            mat.Diffuse = m_particle[i].Color;
            mat.TextureEnable = true;
            Renderer::SetMaterial(mat);

            float size = m_particle[i].Size;
            XMMATRIX world, scale, trans;
            scale = XMMatrixScaling(size, size, size);
            trans = XMMatrixTranslation(
                m_particle[i].position.x,
                m_particle[i].position.y,
                m_particle[i].position.z);
            world = scale * invView * trans;

            Renderer::SetWorldMatrix(world);
            Renderer::GetDeviceContext()->Draw(4, 0);
        }
    }

    Renderer::SetDepthEnable(true);
}

void Particle::SetBurstParameters(const Vector3& center, float force, float initialSize, float maxSize) {
    m_BurstCenter = center;
    m_BurstForce = force;
    m_InitialSize = initialSize;
    m_MaxSize = maxSize;
}

void Particle::TriggerImpactBurst(const Vector3& position, const XMFLOAT4& color) {
    SetParticleMode(ParticleMode::RadialBurst);
    SetBurstParameters(position, 0.1f, 0.2f, 0.8f);
    SetSpawnPosition(position);
    SetParticleColor(color);
}

bool Particle::IsInViewport(Vector3 pos) {
    return (pos.x >= -11.0f && pos.x <= 11.0f &&
        pos.y >= -8.5f && pos.y <= 8.5f);
}

void Particle::SetBackgroundRef(TitleBackground* bg) {
    m_BackgroundRef = bg;
}