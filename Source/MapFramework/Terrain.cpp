// ========== Terrain.cpp ==========
#include "MapFramework\Terrain.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Scene\scene.h"
#include "FrameWork\manager.h"

Terrain::Terrain()
    : m_VertexBuffer(nullptr)
    , m_IndexBuffer(nullptr)
    , m_ModelRenderer(nullptr)
    , m_Collider(nullptr)
    , m_VertexShader(nullptr)
    , m_InputLayout(nullptr)
    , m_PixelShader(nullptr) 
    , m_Initialized(false){
}

void Terrain::Init() {

    if (m_Initialized) {
        return;
    }
    m_Initialized = true;

    if (Manager::HasPreloadedTerrain()) {
        return;  
    }


    m_ModelRenderer = new ModelRenderer();
    m_ModelRenderer->Load("asset\\model\\Field\\rock\\rockTerrain.obj");

    // 加载着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

    // 创建碰撞器
    m_Collider = new TerrainCollider();
    m_Collider->LoadFromModel("asset\\model\\Field\\rock\\rockTerrain.obj");

}

void Terrain::InitFromPreloadedData(const BinaryTerrainData& data) {

    // 加载着色器
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "vertexDirectionLightingVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "vertexDirectionLightingPS.cso");

    CreateGPUResourcesFromData(data);

    LoadTexturesForSubsets(data);

    m_Collider = new TerrainCollider();
    m_Collider->InitFromPreloadedData(data.collisionVertices,
        data.collisionIndices,
        data.localMin,
        data.localMax,
        data.localCenter);

}

void Terrain::CreateGPUResourcesFromData(const BinaryTerrainData& data) {
    // 创建顶点缓冲
    {
        D3D11_BUFFER_DESC bd;
        ZeroMemory(&bd, sizeof(bd));
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(VERTEX_3D) * (UINT)data.vertices.size();
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        bd.CPUAccessFlags = 0;

        D3D11_SUBRESOURCE_DATA sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.pSysMem = data.vertices.data();

        HRESULT hr = Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer);
        if (FAILED(hr)) {
            printf("CreateBuffer failed\n");
        }
    }

    // 创建索引缓冲
    {
        D3D11_BUFFER_DESC bd;
        ZeroMemory(&bd, sizeof(bd));
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(unsigned int) * (UINT)data.indices.size();
        bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        bd.CPUAccessFlags = 0;

        D3D11_SUBRESOURCE_DATA sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.pSysMem = data.indices.data();

        HRESULT hr = Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_IndexBuffer);
        if (FAILED(hr)) {
            printf(" CreateBuffer failed\n");
        }
    }

    // 复制Subset信息
    m_Subsets.resize(data.subsets.size());
    for (size_t i = 0; i < data.subsets.size(); i++) {
        m_Subsets[i].StartIndex = data.subsets[i].startIndex;
        m_Subsets[i].IndexNum = data.subsets[i].indexNum;
        m_Subsets[i].Material.Material = data.subsets[i].material;
        m_Subsets[i].Material.Texture = nullptr;  // 稍后加载
    }
}

void Terrain::LoadTexturesForSubsets(const BinaryTerrainData& data) {
    for (size_t i = 0; i < data.subsets.size(); i++) {
        if (strlen(data.subsets[i].texturePath) == 0) {
            continue;
        }

        // 加载纹理
        TexMetadata metadata;
        ScratchImage image;
        wchar_t wc[256];
        size_t convertedChars = 0;
        mbstowcs_s(&convertedChars, wc, 256, data.subsets[i].texturePath, _TRUNCATE);

        HRESULT hr = LoadFromWICFile(wc, WIC_FLAGS_NONE, &metadata, image);
        if (SUCCEEDED(hr)) {
            hr = CreateShaderResourceView(Renderer::GetDevice(),
                image.GetImages(),
                image.GetImageCount(),
                metadata,
                &m_Subsets[i].Material.Texture);

            if (SUCCEEDED(hr)) {
                m_Subsets[i].Material.Material.TextureEnable = true;
                printf(" texLoaded: %s\n", data.subsets[i].texturePath);
            }
            else {
                printf(" tex can not Load: %s\n", data.subsets[i].texturePath);
                m_Subsets[i].Material.Material.TextureEnable = false;
            }
        }
        else {
            printf(" texLoaded fail: %s\n", data.subsets[i].texturePath);
            m_Subsets[i].Material.Material.TextureEnable = false;
        }
    }
}

void Terrain::Draw() {
    Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);
    Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
    Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

    // 设置世界矩阵
    XMMATRIX world, scale, rot, trans;
    scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
    rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
    trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
    world = scale * rot * trans;
    Renderer::SetWorldMatrix(world);

    //  使用预加载的资源渲染
    if (m_VertexBuffer && m_IndexBuffer) {
        UINT stride = sizeof(VERTEX_3D);
        UINT offset = 0;
        Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
        Renderer::GetDeviceContext()->IASetIndexBuffer(m_IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
        Renderer::GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        for (size_t i = 0; i < m_Subsets.size(); i++) {
            Renderer::SetMaterial(m_Subsets[i].Material.Material);

            if (m_Subsets[i].Material.Texture) {
                Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Subsets[i].Material.Texture);
            }

            Renderer::GetDeviceContext()->DrawIndexed(m_Subsets[i].IndexNum,
                m_Subsets[i].StartIndex, 0);
        }
    }
    else if (m_ModelRenderer) {
        m_ModelRenderer->Draw();
    }
}

void Terrain::Update() {
    if (m_Collider) {
        m_Collider->SetTransform(m_Position, m_Scale, m_Rotation);
    }
}

void Terrain::Release() {

    if (m_Collider) {
        delete m_Collider;
        m_Collider = nullptr;
    }

    if (m_VertexBuffer) {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }

    if (m_IndexBuffer) {
        m_IndexBuffer->Release();
        m_IndexBuffer = nullptr;
    }

    for (auto& subset : m_Subsets) {
        if (subset.Material.Texture) {
            subset.Material.Texture->Release();
        }
    }
    m_Subsets.clear();

    // 传统方式资源
    if (m_ModelRenderer) {
        m_ModelRenderer->Uninit();
        delete m_ModelRenderer;
        m_ModelRenderer = nullptr;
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
}

float Terrain::GetHeightAt(float x, float z) {
    if (m_Collider) {
        return m_Collider->GetHeightAt(x, z);
    }
    return 0.0f;
}

float Terrain::GetHeightDifference(float fromX, float fromZ, float toX, float toZ) {
    if (!m_Collider) return 0.0f;
    float fromHeight = GetHeightAt(fromX, fromZ);
    float toHeight = GetHeightAt(toX, toZ);
    return toHeight - fromHeight;
}

void Terrain::CenterAtOrigin() {
    if (!m_Collider) return;
    Vector3 localCenter = m_Collider->GetLocalCenter();
    m_Position.x = -localCenter.x * m_Scale.x;
    m_Position.y = 0.0;
    m_Position.z = -localCenter.z * m_Scale.z;
}

float Terrain::GetTerrainSizeX() {
    if (m_Collider) {
        return m_Collider->GetWorldSizeX();
    }
    return 0.0f;
}

float Terrain::GetTerrainSizeZ() {
    if (m_Collider) {
        return m_Collider->GetWorldSizeZ();
    }
    return 0.0f;
}

float Terrain::GetTerrainRadius() {
    if (m_Collider) {
        return m_Collider->GetMaxRadius();
    }
    return 0.0f;
}

Vector3 Terrain::GetTerrainWorldCenter() {
    if (m_Collider) {
        return m_Collider->GetWorldCenter();
    }
    return Vector3(0.0f, 0.0f, 0.0f);
}