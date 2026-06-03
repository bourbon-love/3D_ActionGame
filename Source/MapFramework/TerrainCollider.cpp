// ========== TerrainCollider.cpp  ==========
#include "TerrainCollider.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <algorithm>
using namespace std;

TerrainCollider::TerrainCollider() {
    m_Position = Vector3(0.0f, 0.0f, 0.0f);
    m_Scale = Vector3(1.0f, 1.0f, 1.0f);
    m_Rotation = Vector3(0.0f, 0.0f, 0.0f);
    m_CellSize = 10.0f;
}

void TerrainCollider::InitFromPreloadedData(
    const std::vector<XMFLOAT3>& vertices,
    const std::vector<unsigned int>& indices,
    const Vector3& localMin,
    const Vector3& localMax,
    const Vector3& localCenter) {


    m_Triangles.clear();

    // 从顶点和索引构建三角形
    for (size_t i = 0; i < indices.size(); i += 3) {
        if (i + 2 >= indices.size()) break;

        unsigned int idx0 = indices[i];
        unsigned int idx1 = indices[i + 1];
        unsigned int idx2 = indices[i + 2];

        if (idx0 >= vertices.size() || idx1 >= vertices.size() || idx2 >= vertices.size()) {
            continue;
        }

        TerrainTriangle tri;
        tri.v0 = vertices[idx0];
        tri.v1 = vertices[idx1];
        tri.v2 = vertices[idx2];

        // 计算法线
        XMVECTOR edge1 = XMVectorSubtract(XMLoadFloat3(&tri.v1), XMLoadFloat3(&tri.v0));
        XMVECTOR edge2 = XMVectorSubtract(XMLoadFloat3(&tri.v2), XMLoadFloat3(&tri.v0));
        XMVECTOR normal = XMVector3Normalize(XMVector3Cross(edge1, edge2));
        XMStoreFloat3(&tri.normal, normal);

        m_Triangles.push_back(tri);
    }

    // 使用预加载的包围盒信息
    m_LocalMin = localMin;
    m_LocalMax = localMax;
    m_LocalCenter = localCenter;



    // 构建空间网格
    BuildSpatialGrid();

    //  输出网格统计
    if (!m_SpatialGrid.empty()) {
        int minTrisPerCell = INT_MAX;
        int maxTrisPerCell = 0;
        int totalTris = 0;

        for (const auto& pair : m_SpatialGrid) {
            int count = (int)pair.second.size();
            minTrisPerCell = std::min(minTrisPerCell, count);
            maxTrisPerCell = std::max(maxTrisPerCell, count);
            totalTris += count;
        }

    }

}
// 传统加载方式(保持不变)
void TerrainCollider::LoadFromModel(const char* objFilePath) {
    m_Triangles.clear();

    FILE* file = fopen(objFilePath, "rt");
    if (!file) {
        return;
    }

    std::vector<XMFLOAT3> positions;
    std::vector<unsigned int> indices;

    char line[256];

    const int SIMPLIFY_FACTOR = 4;
    int vertexCounter = 0;


    while (fgets(line, sizeof(line), file)) {
        if (line[0] == 'v' && line[1] == ' ') {
            vertexCounter++;
            if (vertexCounter % SIMPLIFY_FACTOR == 0) {
                XMFLOAT3 pos;
                sscanf(line, "v %f %f %f", &pos.x, &pos.y, &pos.z);
                positions.push_back(pos);
            }
        }
    }

    fseek(file, 0, SEEK_SET);

    int faceCounter = 0;
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == 'f' && line[1] == ' ') {
            faceCounter++;
            if (faceCounter % SIMPLIFY_FACTOR != 0) continue;

            int v1, v2, v3, v4;
            int vt1, vt2, vt3, vt4;
            int vn1, vn2, vn3, vn4;

            int matched = sscanf(line, "f %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d",
                &v1, &vt1, &vn1, &v2, &vt2, &vn2, &v3, &vt3, &vn3, &v4, &vt4, &vn4);

            if (matched == 12) {
                v1 = (v1 - 1) / SIMPLIFY_FACTOR;
                v2 = (v2 - 1) / SIMPLIFY_FACTOR;
                v3 = (v3 - 1) / SIMPLIFY_FACTOR;
                v4 = (v4 - 1) / SIMPLIFY_FACTOR;

                if (v1 < positions.size() && v2 < positions.size() &&
                    v3 < positions.size() && v4 < positions.size()) {
                    indices.push_back(v1);
                    indices.push_back(v2);
                    indices.push_back(v3);
                    indices.push_back(v1);
                    indices.push_back(v3);
                    indices.push_back(v4);
                }
            }
            else if (matched == 9) {
                v1 = (v1 - 1) / SIMPLIFY_FACTOR;
                v2 = (v2 - 1) / SIMPLIFY_FACTOR;
                v3 = (v3 - 1) / SIMPLIFY_FACTOR;

                if (v1 < positions.size() && v2 < positions.size() && v3 < positions.size()) {
                    indices.push_back(v1);
                    indices.push_back(v2);
                    indices.push_back(v3);
                }
            }
        }
    }

    fclose(file);


    for (size_t i = 0; i < indices.size(); i += 3) {
        if (i + 2 >= indices.size()) break;

        unsigned int idx0 = indices[i];
        unsigned int idx1 = indices[i + 1];
        unsigned int idx2 = indices[i + 2];

        if (idx0 >= positions.size() || idx1 >= positions.size() || idx2 >= positions.size()) {
            printf("warring: unwork indices %d %d %d\n", idx0, idx1, idx2);
            continue;
        }

        TerrainTriangle tri;
        tri.v0 = positions[idx0];
        tri.v1 = positions[idx1];
        tri.v2 = positions[idx2];

        XMVECTOR edge1 = XMVectorSubtract(XMLoadFloat3(&tri.v1), XMLoadFloat3(&tri.v0));
        XMVECTOR edge2 = XMVectorSubtract(XMLoadFloat3(&tri.v2), XMLoadFloat3(&tri.v0));
        XMVECTOR normal = XMVector3Normalize(XMVector3Cross(edge1, edge2));
        XMStoreFloat3(&tri.normal, normal);

        m_Triangles.push_back(tri);
    }

    BuildSpatialGrid();
}

void TerrainCollider::SetTransform(Vector3 position, Vector3 scale, Vector3 rotation) {
    m_Position = position;
    m_Scale = scale;
    m_Rotation = rotation;

    static bool firstCall = true;
    if (firstCall) {
        printf("TerrainCollider::SetTransform - Pos(%.1f,%.1f,%.1f) Scale(%.1f,%.1f,%.1f)\n",
            position.x, position.y, position.z, scale.x, scale.y, scale.z);
        firstCall = false;
    }
}

float TerrainCollider::GetHeightAt(float x, float z) {
    float localX = (x - m_Position.x) / m_Scale.x;
    float localZ = (z - m_Position.z) / m_Scale.z;

    XMFLOAT3 rayOrigin(localX, 1000.0f, localZ);
    XMFLOAT3 rayDir(0.0f, -1.0f, 0.0f);

    // 使用网格加速查找
    int cx = (int)floor(localX / m_CellSize);
    int cz = (int)floor(localZ / m_CellSize);
    const long long BIG_PRIME = 100003;
    int gridKey = (int)((long long)cx * BIG_PRIME + cz);

    auto iter = m_SpatialGrid.find(gridKey);
    if (iter != m_SpatialGrid.end()) {
        const std::vector<int>& triangleIndices = iter->second;

        float closestDistance = FLT_MAX;
        float foundHeight = 0.0f;
        bool foundIntersection = false;

        for (int triIndex : triangleIndices) {
            const TerrainTriangle& tri = m_Triangles[triIndex];

            float t;
            if (RayTriangleIntersect(rayOrigin, rayDir, tri, t)) {
                if (t < closestDistance) {
                    closestDistance = t;
                    foundHeight = rayOrigin.y + rayDir.y * t;
                    foundIntersection = true;
                }
            }
        }

        if (foundIntersection) {
            float worldHeight = foundHeight * m_Scale.y + m_Position.y;
            return worldHeight;
        }
    }

    return 0.0f;
}

bool TerrainCollider::RayTriangleIntersect(const XMFLOAT3& rayOrigin, const XMFLOAT3& rayDir,
    const TerrainTriangle& triangle, float& t) {

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 方法：平面求交 + 点在三角形内测试
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

    XMVECTOR v0 = XMLoadFloat3(&triangle.v0);
    XMVECTOR v1 = XMLoadFloat3(&triangle.v1);
    XMVECTOR v2 = XMLoadFloat3(&triangle.v2);

    // 计算三角形法线
    XMVECTOR edge1 = XMVectorSubtract(v1, v0);
    XMVECTOR edge2 = XMVectorSubtract(v2, v0);
    XMVECTOR normal = XMVector3Cross(edge1, edge2);

    XMVECTOR rayDirVec = XMLoadFloat3(&rayDir);
    XMVECTOR rayOriginVec = XMLoadFloat3(&rayOrigin);

    // 1. 检查射线是否平行于三角形平面
    float NdotRayDir = XMVectorGetX(XMVector3Dot(normal, rayDirVec));
    if (fabs(NdotRayDir) < 0.0001f) {
        return false;  // 平行
    }

    // 2. 计算射线与平面的交点距离
    float d = XMVectorGetX(XMVector3Dot(normal, v0));
    t = (d - XMVectorGetX(XMVector3Dot(normal, rayOriginVec))) / NdotRayDir;

    // 3. 交点在射线起点后面
    if (t < 0.0f) {
        return false;
    }

    // 4. 计算交点坐标
    XMVECTOR hitPoint = XMVectorAdd(rayOriginVec, XMVectorScale(rayDirVec, t));

    // 5. 检查交点是否在三角形内（边测试法）
    XMVECTOR edge0 = XMVectorSubtract(v1, v0);
    XMVECTOR vp0 = XMVectorSubtract(hitPoint, v0);
    XMVECTOR C = XMVector3Cross(edge0, vp0);
    if (XMVectorGetX(XMVector3Dot(normal, C)) < 0.0f) {
        return false;
    }

    XMVECTOR edge1Test = XMVectorSubtract(v2, v1);
    XMVECTOR vp1 = XMVectorSubtract(hitPoint, v1);
    C = XMVector3Cross(edge1Test, vp1);
    if (XMVectorGetX(XMVector3Dot(normal, C)) < 0.0f) {
        return false;
    }

    XMVECTOR edge2Test = XMVectorSubtract(v0, v2);
    XMVECTOR vp2 = XMVectorSubtract(hitPoint, v2);
    C = XMVector3Cross(edge2Test, vp2);
    if (XMVectorGetX(XMVector3Dot(normal, C)) < 0.0f) {
        return false;
    }

    return true;  // 在三角形内
}void TerrainCollider::BuildSpatialGrid() {
    m_CellSize = 10.0f;
    m_SpatialGrid.clear();

    float minX = FLT_MAX, maxX = -FLT_MAX;
    float minY = FLT_MAX, maxY = -FLT_MAX;
    float minZ = FLT_MAX, maxZ = -FLT_MAX;

    for (size_t i = 0; i < m_Triangles.size(); i++) {
        const TerrainTriangle& tri = m_Triangles[i];

        float triMinX = min(min(tri.v0.x, tri.v1.x), tri.v2.x);
        float triMaxX = max(max(tri.v0.x, tri.v1.x), tri.v2.x);
        float triMinZ = min(min(tri.v0.z, tri.v1.z), tri.v2.z);
        float triMaxZ = max(max(tri.v0.z, tri.v1.z), tri.v2.z);

        minX = min(minX, triMinX);
        maxX = max(maxX, triMaxX);
        minY = min(minY, min(min(tri.v0.y, tri.v1.y), tri.v2.y));
        maxY = max(maxY, max(max(tri.v0.y, tri.v1.y), tri.v2.y));
        minZ = min(minZ, triMinZ);
        maxZ = max(maxZ, triMaxZ);

        int minCellX = (int)floor(triMinX / m_CellSize);
        int maxCellX = (int)floor(triMaxX / m_CellSize);
        int minCellZ = (int)floor(triMinZ / m_CellSize);
        int maxCellZ = (int)floor(triMaxZ / m_CellSize);

        for (int cx = minCellX; cx <= maxCellX; cx++) {
            for (int cz = minCellZ; cz <= maxCellZ; cz++) {
                //  使用相同的哈希算法
                const long long BIG_PRIME = 100003;
                int key = (int)((long long)cx * BIG_PRIME + cz);
                m_SpatialGrid[key].push_back(i);
            }
        }
    }

    // 只在传统加载时更新包围盒
    if (m_LocalMin.x == 0.0f && m_LocalMax.x == 0.0f) {
        m_LocalMin = Vector3(minX, minY, minZ);
        m_LocalMax = Vector3(maxX, maxY, maxZ);
        m_LocalCenter = Vector3((minX + maxX) / 2.0f, (minY + maxY) / 2.0f, (minZ + maxZ) / 2.0f);
    }

}
int TerrainCollider::GetGridKey(float x, float z) {
    int cx = (int)floor(x / m_CellSize);
    int cz = (int)floor(z / m_CellSize);

    const long long BIG_PRIME = 100003; 
    return (int)((long long)cx * BIG_PRIME + cz);
}
Vector3 TerrainCollider::GetWorldMin() const {
    return Vector3(
        m_LocalMin.x * m_Scale.x + m_Position.x,
        m_LocalMin.y * m_Scale.y + m_Position.y,
        m_LocalMin.z * m_Scale.z + m_Position.z
    );
}

Vector3 TerrainCollider::GetWorldMax() const {
    return Vector3(
        m_LocalMax.x * m_Scale.x + m_Position.x,
        m_LocalMax.y * m_Scale.y + m_Position.y,
        m_LocalMax.z * m_Scale.z + m_Position.z
    );
}

Vector3 TerrainCollider::GetWorldCenter() const {
    return Vector3(
        m_LocalCenter.x * m_Scale.x + m_Position.x,
        m_LocalCenter.y * m_Scale.y + m_Position.y,
        m_LocalCenter.z * m_Scale.z + m_Position.z
    );
}

float TerrainCollider::GetWorldSizeX() const {
    return (m_LocalMax.x - m_LocalMin.x) * m_Scale.x;
}

float TerrainCollider::GetWorldSizeZ() const {
    return (m_LocalMax.z - m_LocalMin.z) * m_Scale.z;
}

float TerrainCollider::GetMaxRadius() const {
    float halfSizeX = GetWorldSizeX() / 2.0f;
    float halfSizeZ = GetWorldSizeZ() / 2.0f;
    return sqrtf(halfSizeX * halfSizeX + halfSizeZ * halfSizeZ);
}