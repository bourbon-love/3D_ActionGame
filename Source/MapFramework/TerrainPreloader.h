// TerrainPreloader.h
#pragma once
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include "FrameWork\main.h"
#include "FrameWork\vector3.h"
#include "FrameWork\renderer.h"

// 二进制地形数据结构
struct BinaryTerrainData {
    std::vector<VERTEX_3D> vertices;
    std::vector<unsigned int> indices;
    std::vector<XMFLOAT3> collisionVertices;  
    std::vector<unsigned int> collisionIndices;

    Vector3 localMin;
    Vector3 localMax;
    Vector3 localCenter;

    // Subset信息
    struct SubsetInfo {
        unsigned int startIndex;
        unsigned int indexNum;
        char texturePath[256];
        MATERIAL material;
    };
    std::vector<SubsetInfo> subsets;
};

class TerrainPreloader {
public:
    enum class LoadState {
        NotStarted,    // 未开始
        Loading,       // 加载中
        Completed,     // 完成
        Failed         // 失败
    };

private:
    std::thread m_LoadThread;
    std::atomic<LoadState> m_State;
    std::atomic<float> m_Progress;  // 0.0 - 1.0
    std::mutex m_DataMutex;

    BinaryTerrainData m_TerrainData;
    std::string m_ErrorMessage;

    // 缓存文件路径
    const char* BINARY_CACHE_PATH = "asset\\cache\\terrain.bin";
    const char* OBJ_SOURCE_PATH = "asset\\model\\Field\\rock\\rockTerrain.obj";

public:
    TerrainPreloader();
    ~TerrainPreloader();

    // 开始异步加载
    void StartAsyncLoad();

    // 获取加载状态
    LoadState GetState() const { return m_State.load(); }
    float GetProgress() const { return m_Progress.load(); }
    std::string GetErrorMessage() const { return m_ErrorMessage; }

    // 获取加载完成的数据(主线程调用)
    bool GetTerrainData(BinaryTerrainData& outData);

    // 取消加载
    void CancelLoad();

private:
    // 异步加载线程函数
    void LoadThreadFunc();

    // 检查二进制缓存是否存在且有效
    bool IsCacheValid();

    // 从二进制文件加载
    bool LoadFromBinary();

    // 从OBJ加载并生成缓存
    bool LoadFromOBJAndCache();

    // 保存为二进制文件
    bool SaveToBinary();

    // 简化网格用于碰撞检测
    void SimplifyMeshForCollision(const std::vector<XMFLOAT3>& sourceVertices,
        const std::vector<unsigned int>& sourceIndices,
        std::vector<XMFLOAT3>& outVertices,
        std::vector<unsigned int>& outIndices);
};