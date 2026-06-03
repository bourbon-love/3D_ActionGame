#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "MapFramework\meshField.h"
#include <cassert>
#include "MapFramework\AreaConfig.h"
#include <random>
#include <cmath>

float g_FieldHeight[21][21] = { 0 };

// フラクタル地形生成用の補助関数
class FractalTerrain
{
private:
    static std::mt19937 rng;
    static std::uniform_real_distribution<float> dist;

public:
    static void Initialize(unsigned int seed = 12345)
    {
        rng.seed(seed);
    }

    static float RandomFloat(float min, float max)
    {
        return min + dist(rng) * (max - min);
    }

    // Diamond-Square アルゴリズム
    static void GenerateTerrain(float heightMap[21][21], int size, float roughness, float baseHeight)
    {
        // 初期化：四隅に初期値を設定
        heightMap[0][0] = RandomFloat(baseHeight - 2.0f, baseHeight + 2.0f);
        heightMap[0][size] = RandomFloat(baseHeight - 2.0f, baseHeight + 2.0f);
        heightMap[size][0] = RandomFloat(baseHeight - 2.0f, baseHeight + 2.0f);
        heightMap[size][size] = RandomFloat(baseHeight - 2.0f, baseHeight + 2.0f);

        int stepSize = size;
        float scale = roughness;

        while (stepSize > 1)
        {
            int halfStep = stepSize / 2;

            // Diamond ステップ
            for (int x = halfStep; x < size; x += stepSize)
            {
                for (int z = halfStep; z < size; z += stepSize)
                {
                    float avg = (heightMap[x - halfStep][z - halfStep] +
                        heightMap[x - halfStep][z + halfStep] +
                        heightMap[x + halfStep][z - halfStep] +
                        heightMap[x + halfStep][z + halfStep]) / 4.0f;

                    heightMap[x][z] = avg + RandomFloat(-scale, scale);
                }
            }

            // Square ステップ
            for (int x = 0; x <= size; x += halfStep)
            {
                for (int z = (x + halfStep) % stepSize; z <= size; z += stepSize)
                {
                    float sum = 0.0f;
                    int count = 0;

                    if (x - halfStep >= 0)
                    {
                        sum += heightMap[x - halfStep][z];
                        count++;
                    }
                    if (x + halfStep <= size)
                    {
                        sum += heightMap[x + halfStep][z];
                        count++;
                    }
                    if (z - halfStep >= 0)
                    {
                        sum += heightMap[x][z - halfStep];
                        count++;
                    }
                    if (z + halfStep <= size)
                    {
                        sum += heightMap[x][z + halfStep];
                        count++;
                    }

                    heightMap[x][z] = (sum / count) + RandomFloat(-scale, scale);
                }
            }

            stepSize = halfStep;
            scale *= pow(2.0f, -roughness);
        }
    }

    // 地形を滑らかにする（オプション）
    static void SmoothTerrain(float heightMap[21][21], int size, int iterations)
    {
        for (int iter = 0; iter < iterations; iter++)
        {
            float temp[21][21];

            for (int x = 1; x < size; x++)
            {
                for (int z = 1; z < size; z++)
                {
                    temp[x][z] = (heightMap[x - 1][z] + heightMap[x + 1][z] +
                        heightMap[x][z - 1] + heightMap[x][z + 1] +
                        heightMap[x][z] * 4.0f) / 8.0f;
                }
            }

            for (int x = 1; x < size; x++)
            {
                for (int z = 1; z < size; z++)
                {
                    heightMap[x][z] = temp[x][z];
                }
            }
        }
    }

    // 中央を平坦にする（戦闘エリア用）
    static void FlattenCenter(float heightMap[21][21], int size, float flatHeight, float radius)
    {
        int centerX = size / 2;
        int centerZ = size / 2;

        for (int x = 0; x <= size; x++)
        {
            for (int z = 0; z <= size; z++)
            {
                float dx = (float)(x - centerX);
                float dz = (float)(z - centerZ);
                float distance = sqrt(dx * dx + dz * dz);

                if (distance < radius)
                {
                    // 完全に平坦
                    heightMap[x][z] = flatHeight;
                }
                else if (distance < radius + 3.0f)
                {
                    // 滑らかな遷移
                    float t = (distance - radius) / 3.0f;
                    heightMap[x][z] = flatHeight * (1.0f - t) + heightMap[x][z] * t;
                }
            }
        }
    }

    // 高さを範囲内に制限
    static void ClampHeights(float heightMap[21][21], int size, float minHeight, float maxHeight)
    {
        for (int x = 0; x <= size; x++)
        {
            for (int z = 0; z <= size; z++)
            {
                if (heightMap[x][z] < minHeight) heightMap[x][z] = minHeight;
                if (heightMap[x][z] > maxHeight) heightMap[x][z] = maxHeight;
            }
        }
    }
};

std::mt19937 FractalTerrain::rng;
std::uniform_real_distribution<float> FractalTerrain::dist(0.0f, 1.0f);


void MeshField::Init()
{
    LoadRoomTextures();

    m_CurrentRoomType = AreaType::COMBAT;
    m_CurrentTexture = m_RoomTextures[0];

    // フラクタル地形生成
    GenerateProceduralTerrain(m_CurrentRoomType);

    // 頂点バッファ生成
    {
        for (int x = 0; x <= 20; x++)
        {
            for (int z = 0; z <= 20; z++)
            {
                float y = g_FieldHeight[x][z];
                m_Vertex[x][z].Position = XMFLOAT3((x - 10) * 5.0f, y, (z - 10) * -5.0f);
                m_Vertex[x][z].Normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
                m_Vertex[x][z].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
                m_Vertex[x][z].TexCoord = XMFLOAT2(x * 0.5f, z * 0.5f);
            }
        }

        // 法線ベクトル計算
        for (int x = 1; x <= 19; x++)
        {
            for (int z = 1; z <= 19; z++)
            {
                Vector3 vx, vz, vn;
                vx.x = m_Vertex[x + 1][z].Position.x - m_Vertex[x - 1][z].Position.x;
                vx.y = m_Vertex[x + 1][z].Position.y - m_Vertex[x - 1][z].Position.y;
                vx.z = m_Vertex[x + 1][z].Position.z - m_Vertex[x - 1][z].Position.z;

                vz.x = m_Vertex[x][z - 1].Position.x - m_Vertex[x][z + 1].Position.x;
                vz.y = m_Vertex[x][z - 1].Position.y - m_Vertex[x][z + 1].Position.y;
                vz.z = m_Vertex[x][z - 1].Position.z - m_Vertex[x][z + 1].Position.z;

                vn = cross(vz, vx);
                vn.normalize();

                m_Vertex[x][z].Normal.x = vn.x;
                m_Vertex[x][z].Normal.y = vn.y;
                m_Vertex[x][z].Normal.z = vn.z;
            }
        }

        D3D11_BUFFER_DESC bd;
        ZeroMemory(&bd, sizeof(bd));
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(VERTEX_3D) * 21 * 21;
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = 0;

        D3D11_SUBRESOURCE_DATA sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.pSysMem = m_Vertex;

        Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer);
    }

    // インデックスバッファ生成
    {
        unsigned int index[(22 * 2) * 20 - 2];

        int i = 0;
        for (int x = 0; x < 20; x++)
        {
            for (int z = 0; z < 21; z++)
            {
                index[i++] = x * 21 + z;
                index[i++] = (x + 1) * 21 + z;
            }

            if (x == 19) break;

            index[i++] = (x + 1) * 21 + 20;
            index[i++] = (x + 1) * 21;
        }

        D3D11_BUFFER_DESC bd;
        ZeroMemory(&bd, sizeof(bd));
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(unsigned int) * ((22 * 2) * 20 - 2);
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        bd.CPUAccessFlags = 0;

        D3D11_SUBRESOURCE_DATA sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.pSysMem = index;

        Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_IndexBuffer);
    }

    Renderer::CreateVertexShader(&m_VertexShader, &m_VertexLayout, "fieldVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "fieldPS.cso");
}

void MeshField::GenerateProceduralTerrain(AreaType roomType)
{
    FractalTerrain::Initialize(static_cast<unsigned int>(time(nullptr)));

    switch (roomType)
    {
    case AreaType::COMBAT:
        // 戦闘エリア：中央が平坦で周囲に起伏
        FractalTerrain::GenerateTerrain(g_FieldHeight, 20, 0.6f, 3.0f);
        FractalTerrain::FlattenCenter(g_FieldHeight, 20, 0.0f, 6.0f);
        FractalTerrain::ClampHeights(g_FieldHeight, 20, 0.0f, 8.0f);
        break;

    case AreaType::ELITE:
        // エリートエリア：険しい地形
        FractalTerrain::GenerateTerrain(g_FieldHeight, 20, 0.8f, 5.0f);
        FractalTerrain::SmoothTerrain(g_FieldHeight, 20, 1);
        FractalTerrain::ClampHeights(g_FieldHeight, 20, 1.0f, 10.0f);
        break;

    case AreaType::BOSS:
        // ボスエリア：ドラマチックな起伏
        FractalTerrain::GenerateTerrain(g_FieldHeight, 20, 0.7f, 4.0f);
        FractalTerrain::FlattenCenter(g_FieldHeight, 20, 1.0f, 5.0f);
        FractalTerrain::ClampHeights(g_FieldHeight, 20, 0.0f, 12.0f);
        break;

    case AreaType::SHOP:
        // ショップエリア：ほぼ平坦で穏やか
        FractalTerrain::GenerateTerrain(g_FieldHeight, 20, 0.3f, 2.0f);
        FractalTerrain::SmoothTerrain(g_FieldHeight, 20, 3);
        FractalTerrain::ClampHeights(g_FieldHeight, 20, 0.0f, 3.0f);
        break;

    default:
        FractalTerrain::GenerateTerrain(g_FieldHeight, 20, 0.5f, 3.0f);
        FractalTerrain::ClampHeights(g_FieldHeight, 20, 0.0f, 8.0f);
        break;
    }
}

// 残りのコードは同じ...
void MeshField::Release()
{
    m_VertexBuffer->Release();
    m_IndexBuffer->Release();
    m_VertexShader->Release();
    m_VertexLayout->Release();
    m_PixelShader->Release();

    for (int i = 0; i < 4; i++)
    {
        if (m_RoomTextures[i]) m_RoomTextures[i]->Release();
    }
}

void MeshField::Update()
{
}

void MeshField::Draw()
{
    Renderer::GetDeviceContext()->IASetInputLayout(m_VertexLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;

    Renderer::SetWorldMatrix(world);

    UINT stride = sizeof(VERTEX_3D);
    UINT offset = 0;
    Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    Renderer::GetDeviceContext()->IASetIndexBuffer(m_IndexBuffer, DXGI_FORMAT_R32_UINT, 0);

    MATERIAL material;
    ZeroMemory(&material, sizeof(material));
    material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
    material.TextureEnable = true;
    Renderer::SetMaterial(material);

    Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_CurrentTexture);
    Renderer::GetDeviceContext()->PSSetShaderResources(1, 1, &m_SoliTexture);
    Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    Renderer::GetDeviceContext()->DrawIndexed((22 * 2) * 20 - 2, 0, 0);
}

float MeshField::GetHeight(Vector3 Position)
{
    int x = Position.x / 5.0f + 10.0f;
    int z = Position.z / -5.0f + 10.0f;

    if (x < 0 || x >= 20 || z < 0 || z >= 20) return 0.0f;

    XMFLOAT3 pos0 = m_Vertex[x][z].Position;
    XMFLOAT3 pos1 = m_Vertex[x + 1][z].Position;
    XMFLOAT3 pos2 = m_Vertex[x][z + 1].Position;
    XMFLOAT3 pos3 = m_Vertex[x + 1][z + 1].Position;

    Vector3 v12, v1p;
    v12.x = pos2.x - pos1.x;
    v12.y = pos2.y - pos1.y;
    v12.z = pos2.z - pos1.z;

    v1p.x = Position.x - pos1.x;
    v1p.y = Position.y - pos1.y;
    v1p.z = Position.z - pos1.z;

    float cy = v12.z * v1p.x - v12.x * v1p.z;
    Vector3 n;

    if (cy > 0.0f)
    {
        Vector3 v10;
        v10.x = pos0.x - pos1.x;
        v10.y = pos0.y - pos1.y;
        v10.z = pos0.z - pos1.z;
        n = cross(v10, v12);
    }
    else
    {
        Vector3 v13;
        v13.x = pos3.x - pos1.x;
        v13.y = pos3.y - pos1.y;
        v13.z = pos3.z - pos1.z;
        n = cross(v12, v13);
    }

    float py = -((Position.x - pos1.x) * n.x + (Position.z - pos1.z) * n.z) / n.y + pos1.y;
    return py;
}

void MeshField::LoadRoomTextures()
{
    TexMetadata metadata;
    ScratchImage image;

    const wchar_t* roomTextureFiles[4] = {
        L"asset\\texture\\combat_grass.png",
        L"asset\\texture\\rock.png",
        L"asset\\texture\\lava.png",
        L"asset\\texture\\marble.png"
    };

    const char* roomNames[4] = { "Combat", "Elite", "Boss", "Shop" };

    for (int i = 0; i < 4; i++)
    {
        HRESULT hr = LoadFromWICFile(roomTextureFiles[i], WIC_FLAGS_NONE, &metadata, image);
        if (SUCCEEDED(hr))
        {
            CreateShaderResourceView(Renderer::GetDevice(),
                image.GetImages(), image.GetImageCount(), metadata, &m_RoomTextures[i]);
            printf("Loaded %s room texture successfully\n", roomNames[i]);
        }
        else
        {
            LoadFromWICFile(L"asset\\texture\\ground_grass.jpg", WIC_FLAGS_NONE, &metadata, image);
            CreateShaderResourceView(Renderer::GetDevice(),
                image.GetImages(), image.GetImageCount(), metadata, &m_RoomTextures[i]);
            printf("Failed to load %s texture, using default\n", roomNames[i]);
        }
        assert(m_RoomTextures[i]);
    }
}

void MeshField::SetRoomTexture(AreaType roomType)
{
    if (m_CurrentRoomType == roomType) return;

    m_CurrentRoomType = roomType;

    // 新しい地形を生成
    GenerateProceduralTerrain(roomType);

    // 頂点データを更新
    for (int x = 0; x <= 20; x++)
    {
        for (int z = 0; z <= 20; z++)
        {
            m_Vertex[x][z].Position.y = g_FieldHeight[x][z];
        }
    }

    // 法線を再計算
    for (int x = 1; x <= 19; x++)
    {
        for (int z = 1; z <= 19; z++)
        {
            Vector3 vx, vz, vn;
            vx.x = m_Vertex[x + 1][z].Position.x - m_Vertex[x - 1][z].Position.x;
            vx.y = m_Vertex[x + 1][z].Position.y - m_Vertex[x - 1][z].Position.y;
            vx.z = m_Vertex[x + 1][z].Position.z - m_Vertex[x - 1][z].Position.z;

            vz.x = m_Vertex[x][z - 1].Position.x - m_Vertex[x][z + 1].Position.x;
            vz.y = m_Vertex[x][z - 1].Position.y - m_Vertex[x][z + 1].Position.y;
            vz.z = m_Vertex[x][z - 1].Position.z - m_Vertex[x][z + 1].Position.z;

            vn = cross(vz, vx);
            vn.normalize();

            m_Vertex[x][z].Normal.x = vn.x;
            m_Vertex[x][z].Normal.y = vn.y;
            m_Vertex[x][z].Normal.z = vn.z;
        }
    }

    // 頂点バッファを更新
    Renderer::GetDeviceContext()->UpdateSubresource(m_VertexBuffer, 0, nullptr, m_Vertex, 0, 0);

    // テクスチャを切り替え
    switch (roomType)
    {
    case AreaType::COMBAT:
        m_CurrentTexture = m_RoomTextures[0];
        break;
    case AreaType::ELITE:
        m_CurrentTexture = m_RoomTextures[1];
        break;
    case AreaType::BOSS:
        m_CurrentTexture = m_RoomTextures[2];
        break;
    case AreaType::SHOP:
        m_CurrentTexture = m_RoomTextures[3];
        break;
    default:
        m_CurrentTexture = m_RoomTextures[0];
        break;
    }
}