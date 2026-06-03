// ========== TerrainCollider.h  ==========
#pragma once
#include "FrameWork\main.h"
#include <vector>
#include <unordered_map>
#include "FrameWork\vector3.h"

struct TerrainTriangle {
    XMFLOAT3 v0, v1, v2;
    XMFLOAT3 normal;
};

class TerrainCollider {
private:
    std::vector<TerrainTriangle> m_Triangles;
    Vector3 m_Position;
    Vector3 m_Scale;
    Vector3 m_Rotation;

    Vector3 m_LocalCenter;
    Vector3 m_LocalMin;
    Vector3 m_LocalMax;

    // 空间分割加速结构
    float m_CellSize;
    std::unordered_map<int, std::vector<int>> m_SpatialGrid;

public:
    TerrainCollider();

    // 传统加载方式
    void LoadFromModel(const char* objFilePath);

    // 从预加载数据初始化
    void InitFromPreloadedData(const std::vector<XMFLOAT3>& vertices,
        const std::vector<unsigned int>& indices,
        const Vector3& localMin,
        const Vector3& localMax,
        const Vector3& localCenter);

    void SetTransform(Vector3 position, Vector3 scale, Vector3 rotation);
    float GetHeightAt(float x, float z);

    Vector3 GetLocalCenter() const { return m_LocalCenter; }
    Vector3 GetLocalMin() const { return m_LocalMin; }
    Vector3 GetLocalMax() const { return m_LocalMax; }

    Vector3 GetWorldMin() const;
    Vector3 GetWorldMax() const;
    Vector3 GetWorldCenter() const;

    float GetWorldSizeX() const;
    float GetWorldSizeZ() const;
    float GetMaxRadius() const;

private:
    void BuildSpatialGrid();
    int GetGridKey(float x, float z);
    bool RayTriangleIntersect(const XMFLOAT3& rayOrigin, const XMFLOAT3& rayDir,
        const TerrainTriangle& triangle, float& t);
};