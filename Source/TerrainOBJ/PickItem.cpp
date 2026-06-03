#include "TerrainOBJ\pickItem.h"
#include "FrameWork\renderer.h"
#include "FrameWork\main.h"
#include "FrameWork\manager.h"
#include "FrameWork\camera.h"
#include "FrameWork\texture.h"
#include "Scene\scene.h"
#include "FrameWork\player.h"
#include <cmath>

void PickItem::Init() {
    // 顶点缓冲区创建
    VERTEX_3D vertices[4];

    vertices[0].Position = XMFLOAT3(-0.5f, 0.5f, 0.0f);
    vertices[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[0].TexCoord = XMFLOAT2(0.0f, 0.0f);

    vertices[1].Position = XMFLOAT3(0.5f, 0.5f, 0.0f);
    vertices[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[1].TexCoord = XMFLOAT2(1.0f, 0.0f);

    vertices[2].Position = XMFLOAT3(-0.5f, -0.5f, 0.0f);
    vertices[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[2].TexCoord = XMFLOAT2(0.0f, 1.0f);

    vertices[3].Position = XMFLOAT3(0.5f, -0.5f, 0.0f);
    vertices[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertices[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    vertices[3].TexCoord = XMFLOAT2(1.0f, 1.0f);

    D3D11_BUFFER_DESC bd{};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(VERTEX_3D) * 4;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = vertices;
    Renderer::GetDevice()->CreateBuffer(&bd, &initData, &m_VertexBuffer);

    // 加载纹理
    LoadTexture();

    // 着色器加载
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "shader\\unlitTextureVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "shader\\unlitTexturePS.cso");

    // 初始化动画参数
    m_AnimationTime = 0.0f;
    m_RotationSpeed = 0.0f;      // 旋转速度
    m_BobSpeed = 0.0f;           // 上下浮动速度
    m_BobHeight = 0.0f;          // 上下浮动高度
    m_PulseSpeed = 0.0f;         // 脉冲速度
    m_PulseIntensity = 0.2f;     // 脉冲强度

    // 初始化拾取物品属性
    m_ItemType = PickItemType::DIAMOND;
    m_PickupValue = 10;
    m_IsPickedUp = false;
    m_LifeTime = -1.0f;          
    m_CurrentLifeTime = 0.0f;

    // 初始化消失动画
    m_IsDisappearing = false;
    m_DisappearTime = 0.0f;
    m_DisappearDuration = 1.0f;  

    // 设置默认缩放
    m_Scale = Vector3(1.0f, 1.0f, 1.0f);
}

void PickItem::LoadTexture() {
    switch (m_ItemType) {
    case PickItemType::DIAMOND:
        m_Texture = Texture::Load("asset\\texture\\fire.png");
        break;
   ///* case PickItemType::COIN:
   //     m_Texture = Texture::Load("asset\\texture\\coin.png");
   //     break;
   // case PickItemType::HEALTH_POTION:
   //     m_Texture = Texture::Load("asset\\texture\\health_potion.png");
   //     break;
   // case PickItemType::MANA_POTION:
   //     m_Texture = Texture::Load("asset\\texture\\mana_potion.png");
   //     break;*/
    default:
        m_Texture = Texture::Load("asset\\texture\\fire.png");
        break;
    }
    if (!m_Texture) {
        printf("ERROR: Failed to load diamond texture!\n");
    }
    else {
        printf("Diamond texture loaded successfully\n");
    }
}

void PickItem::Draw() {
    if (m_IsPickedUp) return;

    D3D11_MAPPED_SUBRESOURCE msr;
    Renderer::GetDeviceContext()->Map(m_VertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr);
    VERTEX_3D* vertex = (VERTEX_3D*)msr.pData;

    // 计算脉冲效果（影响alpha值和大小）
    float pulseValue = 0.8f + 0.2f * sinf(m_AnimationTime * m_PulseSpeed);
    float alpha = m_IsDisappearing ?
        (1.0f - m_DisappearTime / m_DisappearDuration) * pulseValue :
        pulseValue;

    // 应用脉冲到顶点大小
    float sizeMultiplier = 1.0f + m_PulseIntensity * sinf(m_AnimationTime * m_PulseSpeed);
    float halfSize = 0.5f * sizeMultiplier;

    // 3x3纹理集的纹理坐标计算
    float tw = 1.0f / 3.0f;  // 每个子纹理的宽度
    float th = 1.0f / 3.0f;  // 每个子纹理的高度

    int diamondIndex = GetDiamondTextureIndex(); 
    int col = diamondIndex % 3;
    int row = diamondIndex / 3; 

    float tx = col * tw;
    float ty = row * th;

    vertex[0].Position = XMFLOAT3(-halfSize, halfSize, 0.0f);
    vertex[0].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[0].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, alpha);
    vertex[0].TexCoord = XMFLOAT2(tx, ty);  // 左上

    vertex[1].Position = XMFLOAT3(halfSize, halfSize, 0.0f);
    vertex[1].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[1].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, alpha);
    vertex[1].TexCoord = XMFLOAT2(tx + tw, ty);  // 右上

    vertex[2].Position = XMFLOAT3(-halfSize, -halfSize, 0.0f);
    vertex[2].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[2].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, alpha);
    vertex[2].TexCoord = XMFLOAT2(tx, ty + th);  // 左下

    vertex[3].Position = XMFLOAT3(halfSize, -halfSize, 0.0f);
    vertex[3].Normal = XMFLOAT3(0.0f, 0.0f, -1.0f);
    vertex[3].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, alpha);
    vertex[3].TexCoord = XMFLOAT2(tx + tw, ty + th);  // 右下

    Renderer::GetDeviceContext()->Unmap(m_VertexBuffer, 0);

    // 设置渲染状态
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 获取相机并计算公告板矩阵
    Camera* camera = Manager::GetScene()->GetGameObject<Camera>();
    if (!camera) return;

    XMMATRIX view = camera->GetViewMatrix();

    XMMATRIX invView = XMMatrixInverse(nullptr, view);
    invView.r[3].m128_f32[0] = 0.0f;
    invView.r[3].m128_f32[1] = 0.0f;
    invView.r[3].m128_f32[2] = 0.0f;

    // 计算浮动位置
    float bobOffset = m_BobHeight * sinf(m_AnimationTime * m_BobSpeed);
    Vector3 animatedPosition = m_Position;
    animatedPosition.y += bobOffset;

    // 设置世界矩阵
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);

    // Y轴旋转动画
    float rotationY = m_AnimationTime * m_RotationSpeed;
    rot = XMMatrixRotationY(rotationY);

    trans = XMMatrixTranslation(animatedPosition.x, animatedPosition.y, animatedPosition.z);

    // 组合矩阵：缩放 -> 公告板旋转 -> Y轴自转 -> 平移
    world = scale * invView * rot * trans;

    Renderer::SetWorldMatrix(world);

    // 设置材质
    MATERIAL material{};
    material.Diffuse = { 1.0f, 1.0f, 1.0f, alpha };
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    // 设置顶点缓冲区和纹理
    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture);

    // 设置绘制状态
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    //// 启用混合以支持透明度
    Renderer::SetDepthEnable(false);

    // 绘制
    Renderer::GetDeviceContext()->Draw(4, 0);

    Renderer::SetDepthEnable(true);
}

void PickItem::Update() {
    if (m_IsPickedUp) return;

    float deltaTime = Manager::GetDeltaTime();

    // 更新动画时间
    UpdateAnimation();

    // 检查生存时间
    if (m_LifeTime > 0.0f) {
        m_CurrentLifeTime += deltaTime;
        if (m_CurrentLifeTime >= m_LifeTime) {
            m_IsDisappearing = true;
        }
    }

    // 更新消失动画
    if (m_IsDisappearing) {
        UpdateDisappearAnimation();
    }

    // 检查与玩家的碰撞
    PLAYER* player = Manager::GetScene()->GetGameObject<PLAYER>();
    if (player && !m_IsDisappearing) {
        Vector3 playerPos = player->GetPosition();
        Vector3 distance = playerPos - m_Position;
        float distanceLength = distance.length();

        // 拾取距离为2米
        if (distanceLength < 2.0f) {
            // 触发拾取
            m_IsPickedUp = true;

            switch (m_ItemType) {
            case PickItemType::DIAMOND:

                break;
                 //case PickItemType::HEALTH_POTION:
                   //  player->Heal(m_PickupValue);
                    // break;

                 }

                 // 销毁对象
                SetDestroy();
            }
        }
    }

void PickItem::UpdateAnimation() {
    float deltaTime = Manager::GetDeltaTime();
    m_AnimationTime += deltaTime;

    if (m_AnimationTime > 1000.0f) {
        m_AnimationTime = fmodf(m_AnimationTime, 6.28318f); // 2π
    }
}

void PickItem::UpdateDisappearAnimation() {
    float deltaTime = Manager::GetDeltaTime();
    m_DisappearTime += deltaTime;

    if (m_DisappearTime >= m_DisappearDuration) {
        SetDestroy();
    }
}

void PickItem::Release() {
    if (m_VertexBuffer) m_VertexBuffer->Release();
    if (m_InputLayout) m_InputLayout->Release();
    if (m_VertexShader) m_VertexShader->Release();
    if (m_PixelShader) m_PixelShader->Release();
}
int PickItem::GetDiamondTextureIndex() {
    switch (m_ItemType) {
    case PickItemType::DIAMOND:
    {
        int totalFrames = 9;
        float animSpeed = 8.0f;
        int currentFrame = (int)(m_AnimationTime * animSpeed) % totalFrames;
        return currentFrame;
    }
    default:
        return 0;  
    }
}