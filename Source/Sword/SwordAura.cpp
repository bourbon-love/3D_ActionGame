// ========== SwordAuraRenderer.cpp ==========
// Sword Aura Renderer - Renders Wu Xing (Five Elements) aura effects around flying sword
// Implements visual effects based on Chinese Five Elements philosophy

#include "Sword\SwordAura.h"
#include "FlyingSword.h"
#include "FrameWork\renderer.h"
#include "FrameWork\manager.h"
#include <cmath>
#include "SwordAttackSystem.h"

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Constructor & Destructor
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

SwordAuraRenderer::SwordAuraRenderer(FlyingSword* sword)
    : m_Sword(sword)
    , m_VertexBuffer(nullptr)
    , m_VertexShader(nullptr)
    , m_InputLayout(nullptr)
    , m_PixelShader(nullptr)
    , m_BlendState(nullptr)
    , m_MaxParticles(15)  // Control particle count
    , m_IsActive(false)
    , m_CurrentElement(WuXingElement::FIRE)
    , m_Intensity(1.0f)
    , m_UpdateTimer(0.0f)
    , m_SpiralSpeed(2.0f)
{
    m_ElementColor = GetElementColor(m_CurrentElement);
    m_AuraParticles.reserve(m_MaxParticles);
}

SwordAuraRenderer::SwordAuraRenderer()
    : m_Sword(nullptr)
    , m_VertexBuffer(nullptr)
    , m_VertexShader(nullptr)
    , m_InputLayout(nullptr)
    , m_PixelShader(nullptr)
    , m_BlendState(nullptr)
    , m_MaxParticles(150)  // Control particle count
    , m_IsActive(false)
    , m_CurrentElement(WuXingElement::FIRE)
    , m_Intensity(1.0f)
    , m_UpdateTimer(0.0f)
    , m_SpiralSpeed(2.0f)
{
    m_ElementColor = GetElementColor(m_CurrentElement);
    m_AuraParticles.reserve(m_MaxParticles);
}

SwordAuraRenderer::~SwordAuraRenderer() {
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Initialization
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::Init() {
    CreateRenderingResources();

    // Initialize all particles
    for (int i = 0; i < m_MaxParticles; i++) {
        AuraParticle particle;
        particle.position = Vector3::Zero();
        particle.color = m_ElementColor;
        particle.size = 1.2f;
        particle.life = 1.0f;
        particle.maxLife = 1.0f;
        particle.lengthRatio = 0.0f;
        particle.spiralAngle = 0.0f;
        particle.radius = 0.3f;
        particle.particleID = i;
        particle.color.w = 0.6f;
        m_AuraParticles.push_back(particle);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Update Loop
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::Update() {
    if (!m_IsActive || !m_Sword) return;

    float deltaTime = Manager::GetDeltaTime();
    m_UpdateTimer += deltaTime;

    // Update particle properties
    UpdateAuraParticles(deltaTime);

    // Generate new particle positions based on element
    GenerateAuraParticles();
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Rendering
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::Draw() {
    if (!m_IsActive || m_AuraParticles.empty()) return;

    UpdateVertexBuffer();

    // Set rendering states
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);

    // Set world matrix
    XMMATRIX world = XMMatrixIdentity();
    Renderer::SetWorldMatrix(world);

    // Set material
    MATERIAL material = {};
    material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.Ambient = XMFLOAT4(0.5f, 0.5f, 0.5f, 1.0f);
    material.Emission = XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f);
    material.TextureEnable = false;
    Renderer::SetMaterial(material);

    // Draw particles
    Renderer::GetDeviceContext()->Draw(static_cast<UINT>(m_AuraParticles.size()), 0);
}

void SwordAuraRenderer::Release() {
    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
    if (m_InputLayout) {
        m_InputLayout->Release();
        m_InputLayout = nullptr;
    }
    if (m_VertexShader) {
        m_VertexShader->Release();
        m_VertexShader = nullptr;
    }
    if (m_PixelShader) {
        m_PixelShader->Release();
        m_PixelShader = nullptr;
    }
    if (m_BlendState) {
        m_BlendState->Release();
        m_BlendState = nullptr;
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Public Control Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::SetWuXingElement(WuXingElement element) {
    m_CurrentElement = element;
    m_ElementColor = GetElementColor(element);
    m_SpiralSpeed = GetElementSpiralSpeed(element);

    // Update all particle colors
    for (auto& particle : m_AuraParticles) {
        particle.color = m_ElementColor;
    }
}

void SwordAuraRenderer::SetActive(bool active) {
    m_IsActive = active;
}

void SwordAuraRenderer::SetIntensity(float intensity) {
    m_Intensity = intensity < 0.0f ? 0.0f : (intensity > 2.0f ? 2.0f : intensity);
}

void SwordAuraRenderer::TriggerBurst() {
    if (!m_IsActive) return;

    // Burst effect - increase opacity and size
    for (auto& particle : m_AuraParticles) {
        particle.color.w = 1.0f;
        particle.size = 0.4f;
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Private Methods
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::CreateRenderingResources() {
    // Create vertex buffer
    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.ByteWidth = sizeof(VERTEX_3D) * m_MaxParticles;
    bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    Renderer::GetDevice()->CreateBuffer(&bufferDesc, nullptr, &m_VertexBuffer);

    // Create shaders
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

    // Create blend state for transparency
    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    Renderer::GetDevice()->CreateBlendState(&blendDesc, &m_BlendState);
}

void SwordAuraRenderer::UpdateAuraParticles(float deltaTime) {
    for (auto& particle : m_AuraParticles) {
        // Restore particle size
        if (particle.size > 0.15f) {
            particle.size = fmaxf(particle.size - deltaTime * 0.5f, 0.15f);
        }

        // Base color
        XMFLOAT4 baseColor = m_ElementColor;

        // Element-specific color effects
        float pulsePhase = m_UpdateTimer * 3.0f + particle.particleID * 0.3f;
        float alpha = 0.8f;

        switch (m_CurrentElement) {
        case WuXingElement::METAL:
            // Metal shimmer effect
            alpha = 0.7f + 0.3f * sinf(pulsePhase * 0.5f);
            baseColor.x = fminf(baseColor.x * (1.0f + 0.2f * sinf(pulsePhase)), 1.0f);
            break;

        case WuXingElement::WOOD:
            // Life force pulsation
            alpha = 0.6f + 0.4f * sinf(pulsePhase * 0.8f);
            baseColor.y = fminf(baseColor.y * (1.0f + 0.1f * sinf(pulsePhase)), 1.0f);
            break;

        case WuXingElement::WATER:
            // Water ripple effect
            alpha = 0.5f + 0.5f * sinf(pulsePhase * 1.2f);
            baseColor.z = fminf(baseColor.z * (1.0f + 0.15f * sinf(pulsePhase * 1.5f)), 1.0f);
            break;

        case WuXingElement::FIRE:
            // Flame flicker effect
            alpha = 0.6f + 0.4f * sinf(pulsePhase * 2.0f);
            baseColor.x = fminf(baseColor.x * (1.0f + 0.3f * sinf(pulsePhase * 3.0f)), 1.0f);
            baseColor.y = fminf(baseColor.y * (1.0f + 0.2f * sinf(pulsePhase * 2.5f)), 1.0f);
            break;

        case WuXingElement::EARTH:
            // Heavy and stable
            alpha = 0.8f + 0.1f * sinf(pulsePhase * 0.3f);
            break;
        }

        alpha *= m_Intensity;
        particle.color = XMFLOAT4(baseColor.x, baseColor.y, baseColor.z, alpha);
    }
}

void SwordAuraRenderer::GenerateAuraParticles() {
    if (!m_Sword) return;

    // Generate particles based on current element
    switch (m_CurrentElement) {
    case WuXingElement::METAL:
        GenerateMetalAura();
        break;
    case WuXingElement::WOOD:
        GenerateWoodAura();
        break;
    case WuXingElement::WATER:
        GenerateWaterAura();
        break;
    case WuXingElement::FIRE:
        GenerateFireAura();
        break;
    case WuXingElement::EARTH:
        GenerateEarthAura();
        break;
    }
}

void SwordAuraRenderer::UpdateVertexBuffer() {
    D3D11_MAPPED_SUBRESOURCE mappedResource;
    HRESULT hr = Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    if (SUCCEEDED(hr)) {
        VERTEX_3D* vertices = (VERTEX_3D*)mappedResource.pData;

        // Copy particle data to vertex buffer
        for (int i = 0; i < m_AuraParticles.size(); i++) {
            const AuraParticle& particle = m_AuraParticles[i];

            vertices[i].Position = XMFLOAT3(particle.position.x, particle.position.y, particle.position.z);
            vertices[i].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
            vertices[i].Diffuse = particle.color;
            vertices[i].TexCoord = XMFLOAT2(0.0f, 0.0f);
        }

        Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Sword Direction Helpers
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

Vector3 SwordAuraRenderer::GetSwordForward() const {
    Vector3 rotation = m_Sword->GetRotation();
    XMMATRIX rotMatrix = XMMatrixRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);

    XMVECTOR forward = XMVector3Transform(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotMatrix);

    Vector3 result;
    XMStoreFloat3((XMFLOAT3*)&result, forward);
    return result;
}

Vector3 SwordAuraRenderer::GetSwordRight() const {
    Vector3 rotation = m_Sword->GetRotation();
    XMMATRIX rotMatrix = XMMatrixRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);

    XMVECTOR right = XMVector3Transform(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotMatrix);

    Vector3 result;
    XMStoreFloat3((XMFLOAT3*)&result, right);
    return result;
}

Vector3 SwordAuraRenderer::GetSwordUp() const {
    Vector3 rotation = m_Sword->GetRotation();
    XMMATRIX rotMatrix = XMMatrixRotationRollPitchYaw(rotation.x, rotation.y, rotation.z);

    XMVECTOR up = XMVector3Transform(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), rotMatrix);

    Vector3 result;
    XMStoreFloat3((XMFLOAT3*)&result, up);
    return result;
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Element Configuration
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

XMFLOAT4 SwordAuraRenderer::GetElementColor(WuXingElement element) {
    switch (element) {
    case WuXingElement::METAL: return XMFLOAT4(1.0f, 0.9f, 0.2f, 1.0f);  // Gold
    case WuXingElement::WOOD:  return XMFLOAT4(0.3f, 1.0f, 0.3f, 1.0f);  // Green
    case WuXingElement::WATER: return XMFLOAT4(0.2f, 0.8f, 1.0f, 1.0f);  // Blue
    case WuXingElement::FIRE:  return XMFLOAT4(1.0f, 0.5f, 0.1f, 1.0f);  // Orange-Red
    case WuXingElement::EARTH: return XMFLOAT4(1.0f, 0.7f, 0.3f, 1.0f);  // Brown-Yellow
    default: return XMFLOAT4(1.0f, 1.0f, 1.0f, 0.8f);
    }
}

float SwordAuraRenderer::GetElementSpiralSpeed(WuXingElement element) {
    switch (element) {
    case WuXingElement::METAL: return 1.5f;
    case WuXingElement::WOOD:  return 2.5f;
    case WuXingElement::WATER: return 3.0f;
    case WuXingElement::FIRE:  return 4.0f;
    case WuXingElement::EARTH: return 1.0f;
    default: return 2.0f;
    }
}

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// Element-Specific Aura Generation
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

void SwordAuraRenderer::GenerateMetalAura() {
    // Get sword real-time position and rotation
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordForward = GetSwordForward();
    Vector3 swordRight = GetSwordRight();
    Vector3 swordUp = GetSwordUp();

    float swordLength = 2.0f;
    float time = m_UpdateTimer;

    int phantomCount = 5; // 5 phantom swords
    int particlesPerPhantom = m_AuraParticles.size() / phantomCount;

    for (int i = 0; i < m_AuraParticles.size(); i++) {
        AuraParticle& particle = m_AuraParticles[i];

        int phantomIndex = i / particlesPerPhantom;
        int particleInPhantom = i % particlesPerPhantom;

        // Position offset for each phantom sword
        float phantomAngle = phantomIndex * (XM_2PI / phantomCount) + time * 1.5f;
        float phantomRadius = 0.4f + 0.1f * sinf(time * 2.0f + phantomIndex);

        Vector3 phantomCenter = swordPos +
            swordRight * (cosf(phantomAngle) * phantomRadius) +
            swordUp * (sinf(phantomAngle) * phantomRadius);

        // Distribute particles along phantom sword length
        float lengthRatio = (float)particleInPhantom / (float)(particlesPerPhantom - 1);
        particle.position = phantomCenter + swordForward * (lengthRatio * swordLength * 0.8f - swordLength * 0.4f);

        particle.lengthRatio = lengthRatio;
        particle.particleID = i;

        // Phantom sword opacity varies with distance
        float phantomAlpha = 0.6f + 0.2f * sinf(time * 3.0f + phantomIndex);
        particle.color.w = phantomAlpha * m_Intensity;
    }
}

void SwordAuraRenderer::GenerateWoodAura() {
    // Get sword real-time position and rotation
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordForward = GetSwordForward();
    Vector3 swordRight = GetSwordRight();
    Vector3 swordUp = GetSwordUp();

    float swordLength = 2.0f;
    float time = m_UpdateTimer;

    for (int i = 0; i < m_AuraParticles.size(); i++) {
        AuraParticle& particle = m_AuraParticles[i];

        particle.lengthRatio = (float)i / (float)(m_AuraParticles.size() - 1);
        Vector3 basePos = swordPos + swordForward * (particle.lengthRatio * swordLength - swordLength * 0.3f);

        // Create double helix
        bool isFirstHelix = (i % 2 == 0);
        float helixPhase = isFirstHelix ? 0.0f : XM_PI;

        float spiralAngle = time * 3.0f + particle.lengthRatio * XM_2PI * 2.5f + helixPhase;
        float radius = (0.22f + 0.08f * sinf(particle.lengthRatio * XM_PI)) * m_Intensity;

        // Growth effect - gradually increase from hilt to tip
        float growthFactor = 0.5f + 0.5f * particle.lengthRatio;
        radius *= growthFactor;

        particle.position = basePos +
            swordRight * (cosf(spiralAngle) * radius) +
            swordUp * (sinf(spiralAngle) * radius);

        particle.particleID = i;
    }
}

void SwordAuraRenderer::GenerateWaterAura() {
    // Get sword real-time position and rotation
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordForward = GetSwordForward();
    Vector3 swordRight = GetSwordRight();
    Vector3 swordUp = GetSwordUp();

    float swordLength = 2.0f;
    float time = m_UpdateTimer;

    for (int i = 0; i < m_AuraParticles.size(); i++) {
        AuraParticle& particle = m_AuraParticles[i];

        particle.lengthRatio = (float)i / (float)(m_AuraParticles.size() - 1);
        Vector3 basePos = swordPos + swordForward * (particle.lengthRatio * swordLength - swordLength * 0.3f);

        // Flowing water multi-layer spiral
        float layerOffset = (i % 3) * (XM_2PI / 3.0f); // Three-layer spiral
        float spiralAngle = time * 4.0f + particle.lengthRatio * XM_2PI * 3.0f + layerOffset;

        // Wave-like radius variation
        float waveRadius = 0.25f + 0.1f * sinf(time * 3.0f + particle.lengthRatio * 6.0f);
        waveRadius *= m_Intensity;

        // Flow sensation position offset
        float flowOffset = sinf(time * 5.0f - particle.lengthRatio * 8.0f) * 0.05f;

        particle.position = basePos +
            swordRight * (cosf(spiralAngle) * waveRadius + flowOffset) +
            swordUp * (sinf(spiralAngle) * waveRadius);

        particle.particleID = i;
    }
}

void SwordAuraRenderer::GenerateFireAura() {
    // Get sword real-time position and rotation
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordForward = GetSwordForward();
    Vector3 swordRight = GetSwordRight();
    Vector3 swordUp = GetSwordUp();

    float swordLength = 2.0f;
    float time = m_UpdateTimer;

    for (int i = 0; i < m_AuraParticles.size(); i++) {
        AuraParticle& particle = m_AuraParticles[i];

        particle.lengthRatio = (float)i / (float)(m_AuraParticles.size() - 1);
        Vector3 basePos = swordPos + swordForward * (particle.lengthRatio * swordLength - swordLength * 0.3f);

        // Lightning zigzag path
        float electricAngle = time * 8.0f + particle.lengthRatio * XM_2PI * 4;
        float electricRadius = 0.2f + 0.15f * sinf(time * 12.0f + i * 0.5f);

        // Add random jitter to simulate unstable arc
        static float lastJitterTime = 0;
        static float jitterValues[200]; // Assume max 200 particles
        if (time - lastJitterTime > 0.05f) { // Update jitter every 50ms
            for (int j = 0; j < 200; j++) {
                jitterValues[j] = ((float)rand() / RAND_MAX - 0.5f) * 0.08f;
            }
            lastJitterTime = time;
        }

        electricRadius += jitterValues[i % 200];
        electricRadius *= m_Intensity;

        // Create zigzag spiral
        float zigzag = sinf(particle.lengthRatio * 25.0f + time * 18.0f) * 0.06f;

        particle.position = basePos +
            swordRight * (cosf(electricAngle) * (electricRadius + zigzag)) +
            swordUp * (sinf(electricAngle) * (electricRadius + zigzag));

        particle.particleID = i;
    }
}

void SwordAuraRenderer::GenerateEarthAura() {
    // Get sword real-time position and rotation
    Vector3 swordPos = m_Sword->GetPosition();
    Vector3 swordForward = GetSwordForward();
    Vector3 swordRight = GetSwordRight();
    Vector3 swordUp = GetSwordUp();

    float swordLength = 2.0f;
    float time = m_UpdateTimer;

    int particlesPerLayer = 8; // More particles per layer for heavy appearance
    int layerCount = m_AuraParticles.size() / particlesPerLayer;

    for (int i = 0; i < m_AuraParticles.size(); i++) {
        AuraParticle& particle = m_AuraParticles[i];

        int layerIndex = i / particlesPerLayer;
        int particleInLayer = i % particlesPerLayer;

        particle.lengthRatio = (float)layerIndex / (float)(layerCount - 1);
        Vector3 basePos = swordPos + swordForward * (particle.lengthRatio * swordLength - swordLength * 0.3f);

        // Shield layer angle distribution
        float shieldAngle = (float)particleInLayer / particlesPerLayer * XM_2PI;

        // Slow shield pulsation - Earth element heavy and stable
        float pulse = 0.9f + 0.1f * sinf(time * 0.8f + particle.lengthRatio);
        float radius = 0.35f * pulse * m_Intensity; // Larger radius for heavy appearance

        // Slight vertical float
        float verticalOffset = sinf(time * 1.2f + shieldAngle) * 0.02f;

        particle.position = basePos +
            swordRight * (cosf(shieldAngle) * radius) +
            swordUp * (sinf(shieldAngle) * radius + verticalOffset);

        particle.particleID = i;
    }
}