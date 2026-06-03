// AreaWall.h 
#pragma once
#include "TerrainOBJ\wave.h" 

enum class WallState {
    CLOSED,
    OPENING,
    OPEN,
    CLOSING
};

class AreaWall : public Wave {
private:
    WallState m_State;

    // 墙体的物理参数
    Vector3 m_StartPoint;
    Vector3 m_EndPoint;
    float m_Height;
    Vector3 m_Center;
    float m_Length;

public:
    void Init() override;
    void Update() override; 
    void Draw() override;    
    void Release() override;

    //  墙体特有接口
    void InitWall(Vector3 start, Vector3 end, float height);  // 重命名避免冲突
    void Open();
    void Close();

    // 碰撞检测
    bool IsBlocking(const Vector3& position) const;

    // 状态查询
    WallState GetState() const { return m_State; }
    bool IsOpen() const { return m_State == WallState::OPEN; }
};