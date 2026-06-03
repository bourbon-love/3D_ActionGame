// TerrainPreloader.cpp
#include "MapFramework\TerrainPreloader.h"
#include "FrameWork\modelRenderer.h"
#include <fstream>
#include <stdio.h>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

// 二进制文件头标识
const unsigned int TERRAIN_BINARY_MAGIC = 0x5445524E;  // "TERN"
const unsigned int TERRAIN_BINARY_VERSION = 1;

TerrainPreloader::TerrainPreloader()
    : m_State(LoadState::NotStarted), m_Progress(0.0f) {
}

TerrainPreloader::~TerrainPreloader() {
    CancelLoad();
}

void TerrainPreloader::StartAsyncLoad() {
    if (m_State == LoadState::Loading) {
        return;
    }

    m_State = LoadState::Loading;
    m_Progress = 0.0f;

    // 启动异步加载线程
    m_LoadThread = std::thread(&TerrainPreloader::LoadThreadFunc, this);
}

void TerrainPreloader::CancelLoad() {
    if (m_LoadThread.joinable()) {
        // 简单等待完成
        m_LoadThread.join();
    }
}

bool TerrainPreloader::GetTerrainData(BinaryTerrainData& outData) {
    if (m_State != LoadState::Completed) {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_DataMutex);
    outData = m_TerrainData;
    return true;
}

void TerrainPreloader::LoadThreadFunc() {

    try {
        m_Progress = 0.1f;

        if (IsCacheValid()) {
            if (LoadFromBinary()) {
                m_State = LoadState::Completed;
                m_Progress = 1.0f;
                return;
            }
        }

        m_Progress = 0.2f;

        if (LoadFromOBJAndCache()) {
            m_State = LoadState::Completed;
            m_Progress = 1.0f;
        }
        else {
            m_State = LoadState::Failed;
            m_ErrorMessage = "OBJ load fail";
        }

    }
    catch (const std::exception& e) {
        m_State = LoadState::Failed;
        m_ErrorMessage = e.what();
    }
}

bool TerrainPreloader::IsCacheValid() {
    std::ifstream file(BINARY_CACHE_PATH, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    unsigned int magic, version;
    file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file.read(reinterpret_cast<char*>(&version), sizeof(version));

    return magic == TERRAIN_BINARY_MAGIC && version == TERRAIN_BINARY_VERSION;
}

bool TerrainPreloader::LoadFromBinary() {
    std::ifstream file(BINARY_CACHE_PATH, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_DataMutex);

    try {
        // 读取文件头
        unsigned int magic, version;
        file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        file.read(reinterpret_cast<char*>(&version), sizeof(version));

        if (magic != TERRAIN_BINARY_MAGIC || version != TERRAIN_BINARY_VERSION) {
            return false;
        }

        m_Progress = 0.3f;

        // 读取渲染顶点
        size_t vertexCount;
        file.read(reinterpret_cast<char*>(&vertexCount), sizeof(vertexCount));
        m_TerrainData.vertices.resize(vertexCount);
        file.read(reinterpret_cast<char*>(m_TerrainData.vertices.data()),
            vertexCount * sizeof(VERTEX_3D));

        m_Progress = 0.5f;

        // 读取渲染索引
        size_t indexCount;
        file.read(reinterpret_cast<char*>(&indexCount), sizeof(indexCount));
        m_TerrainData.indices.resize(indexCount);
        file.read(reinterpret_cast<char*>(m_TerrainData.indices.data()),
            indexCount * sizeof(unsigned int));

        m_Progress = 0.6f;

        // 读取碰撞顶点
        size_t collisionVertexCount;
        file.read(reinterpret_cast<char*>(&collisionVertexCount), sizeof(collisionVertexCount));
        m_TerrainData.collisionVertices.resize(collisionVertexCount);
        file.read(reinterpret_cast<char*>(m_TerrainData.collisionVertices.data()),
            collisionVertexCount * sizeof(XMFLOAT3));

        // 读取碰撞索引
        size_t collisionIndexCount;
        file.read(reinterpret_cast<char*>(&collisionIndexCount), sizeof(collisionIndexCount));
        m_TerrainData.collisionIndices.resize(collisionIndexCount);
        file.read(reinterpret_cast<char*>(m_TerrainData.collisionIndices.data()),
            collisionIndexCount * sizeof(unsigned int));

        m_Progress = 0.7f;

        // 读取包围盒
        file.read(reinterpret_cast<char*>(&m_TerrainData.localMin), sizeof(Vector3));
        file.read(reinterpret_cast<char*>(&m_TerrainData.localMax), sizeof(Vector3));
        file.read(reinterpret_cast<char*>(&m_TerrainData.localCenter), sizeof(Vector3));

        m_Progress = 0.8f;

        // 读取Subset信息
        size_t subsetCount;
        file.read(reinterpret_cast<char*>(&subsetCount), sizeof(subsetCount));
        m_TerrainData.subsets.resize(subsetCount);
        for (auto& subset : m_TerrainData.subsets) {
            file.read(reinterpret_cast<char*>(&subset.startIndex), sizeof(subset.startIndex));
            file.read(reinterpret_cast<char*>(&subset.indexNum), sizeof(subset.indexNum));
            file.read(reinterpret_cast<char*>(&subset.texturePath), sizeof(subset.texturePath));
            file.read(reinterpret_cast<char*>(&subset.material), sizeof(subset.material));
        }

        m_Progress = 0.9f;


        return true;

    }
    catch (...) {
        return false;
    }
}

bool TerrainPreloader::LoadFromOBJAndCache() {
    // 使用ModelRenderer的LoadObj函数
    MODEL_OBJ modelObj;
    ModelRenderer::LoadObj(OBJ_SOURCE_PATH, &modelObj);

    if (modelObj.VertexNum == 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(m_DataMutex);

    m_Progress = 0.4f;

    // 复制渲染数据
    m_TerrainData.vertices.assign(modelObj.VertexArray,
        modelObj.VertexArray + modelObj.VertexNum);
    m_TerrainData.indices.assign(modelObj.IndexArray,
        modelObj.IndexArray + modelObj.IndexNum);

    m_Progress = 0.5f;

    // 从渲染顶点提取位置信息用于碰撞
    std::vector<XMFLOAT3> sourcePositions;
    sourcePositions.reserve(modelObj.VertexNum);
    for (unsigned int i = 0; i < modelObj.VertexNum; i++) {
        sourcePositions.push_back(modelObj.VertexArray[i].Position);
    }

    // 简化网格用于碰撞检测
    SimplifyMeshForCollision(sourcePositions, m_TerrainData.indices,
        m_TerrainData.collisionVertices,
        m_TerrainData.collisionIndices);

    m_Progress = 0.6f;

    // 计算包围盒
    if (!sourcePositions.empty()) {
        float minX = FLT_MAX, maxX = -FLT_MAX;
        float minY = FLT_MAX, maxY = -FLT_MAX;
        float minZ = FLT_MAX, maxZ = -FLT_MAX;

        for (const auto& pos : sourcePositions) {
            minX = std::min(minX, pos.x);
            maxX = std::max(maxX, pos.x);
            minY = std::min(minY, pos.y);
            maxY = std::max(maxY, pos.y);
            minZ = std::min(minZ, pos.z);
            maxZ = std::max(maxZ, pos.z);
        }

        m_TerrainData.localMin = Vector3(minX, minY, minZ);
        m_TerrainData.localMax = Vector3(maxX, maxY, maxZ);
        m_TerrainData.localCenter = Vector3((minX + maxX) / 2.0f,
            (minY + maxY) / 2.0f,
            (minZ + maxZ) / 2.0f);
    }

    m_Progress = 0.7f;

    // 复制Subset信息
    m_TerrainData.subsets.resize(modelObj.SubsetNum);
    for (unsigned int i = 0; i < modelObj.SubsetNum; i++) {
        auto& src = modelObj.SubsetArray[i];
        auto& dst = m_TerrainData.subsets[i];

        dst.startIndex = src.StartIndex;
        dst.indexNum = src.IndexNum;
        strcpy_s(dst.texturePath, src.Material.TextureName);
        dst.material = src.Material.Material;
    }

    m_Progress = 0.8f;

    // 保存缓存
    SaveToBinary();

    m_Progress = 0.9f;

    // 清理原始数据
    delete[] modelObj.VertexArray;
    delete[] modelObj.IndexArray;
    delete[] modelObj.SubsetArray;

    printf(" OBJ loaded\n");
    return true;
}

bool TerrainPreloader::SaveToBinary() {
    // 确保缓存目录存在
    char dir[MAX_PATH];
    strcpy_s(dir, BINARY_CACHE_PATH);
    PathRemoveFileSpec(dir);
    CreateDirectoryA(dir, nullptr);

    std::ofstream file(BINARY_CACHE_PATH, std::ios::binary);
    if (!file.is_open()) {
        printf("can not preload file\n");
        return false;
    }

    try {
        // 写入文件头
        unsigned int magic = TERRAIN_BINARY_MAGIC;
        unsigned int version = TERRAIN_BINARY_VERSION;
        file.write(reinterpret_cast<const char*>(&magic), sizeof(magic));
        file.write(reinterpret_cast<const char*>(&version), sizeof(version));

        // 写入渲染顶点
        size_t vertexCount = m_TerrainData.vertices.size();
        file.write(reinterpret_cast<const char*>(&vertexCount), sizeof(vertexCount));
        file.write(reinterpret_cast<const char*>(m_TerrainData.vertices.data()),
            vertexCount * sizeof(VERTEX_3D));

        // 写入渲染索引
        size_t indexCount = m_TerrainData.indices.size();
        file.write(reinterpret_cast<const char*>(&indexCount), sizeof(indexCount));
        file.write(reinterpret_cast<const char*>(m_TerrainData.indices.data()),
            indexCount * sizeof(unsigned int));

        // 写入碰撞顶点
        size_t collisionVertexCount = m_TerrainData.collisionVertices.size();
        file.write(reinterpret_cast<const char*>(&collisionVertexCount), sizeof(collisionVertexCount));
        file.write(reinterpret_cast<const char*>(m_TerrainData.collisionVertices.data()),
            collisionVertexCount * sizeof(XMFLOAT3));

        // 写入碰撞索引
        size_t collisionIndexCount = m_TerrainData.collisionIndices.size();
        file.write(reinterpret_cast<const char*>(&collisionIndexCount), sizeof(collisionIndexCount));
        file.write(reinterpret_cast<const char*>(m_TerrainData.collisionIndices.data()),
            collisionIndexCount * sizeof(unsigned int));

        // 写入包围盒
        file.write(reinterpret_cast<const char*>(&m_TerrainData.localMin), sizeof(Vector3));
        file.write(reinterpret_cast<const char*>(&m_TerrainData.localMax), sizeof(Vector3));
        file.write(reinterpret_cast<const char*>(&m_TerrainData.localCenter), sizeof(Vector3));

        // 写入Subset信息
        size_t subsetCount = m_TerrainData.subsets.size();
        file.write(reinterpret_cast<const char*>(&subsetCount), sizeof(subsetCount));
        for (const auto& subset : m_TerrainData.subsets) {
            file.write(reinterpret_cast<const char*>(&subset.startIndex), sizeof(subset.startIndex));
            file.write(reinterpret_cast<const char*>(&subset.indexNum), sizeof(subset.indexNum));
            file.write(reinterpret_cast<const char*>(&subset.texturePath), sizeof(subset.texturePath));
            file.write(reinterpret_cast<const char*>(&subset.material), sizeof(subset.material));
        }

        return true;

    }
    catch (...) {
        printf(" can not save file\n");
        return false;
    }
}

void TerrainPreloader::SimplifyMeshForCollision(
    const std::vector<XMFLOAT3>& sourceVertices,
    const std::vector<unsigned int>& sourceIndices,
    std::vector<XMFLOAT3>& outVertices,
    std::vector<unsigned int>& outIndices) {

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 策略：保留高度变化大的区域，简化平坦区域
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    std::unordered_map<unsigned int, unsigned int> vertexMap;
    outVertices.clear();
    outIndices.clear();

    // 遍历所有三角形
    for (size_t i = 0; i < sourceIndices.size(); i += 3) {
        if (i + 2 >= sourceIndices.size()) break;

        // 获取三角形的三个顶点
        unsigned int idx0 = sourceIndices[i];
        unsigned int idx1 = sourceIndices[i + 1];
        unsigned int idx2 = sourceIndices[i + 2];

        XMFLOAT3 v0 = sourceVertices[idx0];
        XMFLOAT3 v1 = sourceVertices[idx1];
        XMFLOAT3 v2 = sourceVertices[idx2];

        //  计算三角形的高度变化
        float minY = fminf(fminf(v0.y, v1.y), v2.y);
        float maxY = fmaxf(fmaxf(v0.y, v1.y), v2.y);
        float heightVariation = maxY - minY;

        //  决定是否保留这个三角形
        bool shouldKeep = false;

        // 1. 高度变化大的区域必须保留（斜坡、悬崖）
        if (heightVariation > 0.5f) {
            shouldKeep = true;
        }
        // 2. 平坦区域每4个保留1个
        else if (i % 12 == 0) {  // 每4个三角形保留1个
            shouldKeep = true;
        }

        if (shouldKeep) {
            // 添加顶点（去重）
            for (int j = 0; j < 3; j++) {
                unsigned int oldIndex = sourceIndices[i + j];

                if (vertexMap.find(oldIndex) == vertexMap.end()) {
                    unsigned int newIndex = (unsigned int)outVertices.size();
                    vertexMap[oldIndex] = newIndex;
                    outVertices.push_back(sourceVertices[oldIndex]);
                }

                outIndices.push_back(vertexMap[oldIndex]);
            }
        }
    }

}