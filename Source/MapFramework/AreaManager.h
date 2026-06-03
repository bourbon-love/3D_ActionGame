// AreaManager.h 
#pragma once

#include "FrameWork\vector3.h"
#include "MapFramework\AreaConfig.h"  
#include <string>
#include <vector>

// ========== 前向声明 ==========
class AreaWall;
class Terrain;

// ========== 区域结构 ==========
struct BattleArea {
    Vector3 center;
    float radius;
    std::string areaName;
};

// ========== AreaManager 类 ==========
class AreaManager {
private:
    static AreaManager* s_Instance;

    // 区域信息
    BattleArea m_MainArea;
    bool m_HasActiveArea;

    // 十字墙体系统
    AreaWall* m_WallBetween_NW_NE; 
    AreaWall* m_WallBetween_NW_SW;  
    AreaWall* m_WallBetween_NE_SE;  
    AreaWall* m_WallBetween_SW_SE;  

    // 当前活跃象限
    ActiveQuadrant m_ActiveQuadrant;
    QuadrantStaticConfig m_QuadrantConfigs[4];

    // 象限系统
    enum class TerrainQuadrant {
        NORTHWEST,
        NORTHEAST,
        SOUTHWEST,
        SOUTHEAST
    };

    AreaManager();
    ~AreaManager();

public:
    static AreaManager* GetInstance();
    static void DestroyInstance();

    // 区域初始化
    void InitializeAreas();
    void SetupMainArea(const Vector3& center, float radius, const std::string& name);

    void CreateFourWalls();

    void OpenWall_NW_NE();
    void OpenWall_NW_SW();
    void OpenWall_NE_SE();
    void OpenWall_SW_SE();
    void OpenAllWalls();
    void CloseAllWalls();

    Vector3 GetWallPosition_NW_NE() const;
    Vector3 GetWallPosition_NW_SW() const;
    Vector3 GetWallPosition_NE_SE() const;
    Vector3 GetWallPosition_SW_SE() const;

    // 象限管理
    void SetActiveQuadrant(ActiveQuadrant quadrant);
    ActiveQuadrant GetActiveQuadrant() const { return m_ActiveQuadrant; }
    bool IsPositionInActiveQuadrant(const Vector3& position) const;
    Vector3 GetQuadrantCenter(ActiveQuadrant quadrant) const;

    // 碰撞检测
    bool IsPositionBlockedByCrossWalls(const Vector3& position) const;

    // 象限检测
    TerrainQuadrant GetQuadrant(const Vector3& position) const;
    const char* GetQuadrantName(const Vector3& position) const;

    void InitQuadrants();
    void SpawnQuadrantEnemies(ActiveQuadrant quadrant);
    bool IsCurrentQuadrantCleared();
    void OnQuadrantCleared(ActiveQuadrant quadrant);
    /// 获取象限配置
    const QuadrantStaticConfig* GetQuadrantConfig(ActiveQuadrant quadrant) const;

    // 区域查询
    bool HasActiveArea() const { return m_HasActiveArea; }
    const BattleArea* GetMainArea() const { return &m_MainArea; }
    const BattleArea* GetCurrentArea() const { return &m_MainArea; }

    // 工具方法
    float CalculateDistance2D(const Vector3& pos1, const Vector3& pos2);
    void TriggerVictoryCinematic(ActiveQuadrant quadrant);


private:
    void ConfigureNorthWest();
    void ConfigureNorthEast();
    void ConfigureSouthWest();
    void ConfigureSouthEast();
};