#pragma once
#include "FrameWork\gameObject.h"
#include "FrameWork\renderer.h" 
#include <vector>

struct TrailPoint {
    Vector3 position;    // à íu
    float lifetime;      // ôîó]ê∂ñΩ
    float maxLifetime;   // ç≈ëÂê∂ñΩ
    float width;         

    TrailPoint(const Vector3& pos, float life, float w)
        : position(pos), lifetime(life), maxLifetime(life), width(w) {
    }
};

class SwordTrail : public GameObject {
private:
    ID3D11Buffer* m_VertexBuffer;
    ID3D11Buffer* m_IndexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ID3D11BlendState* m_BlendState;

    std::vector<TrailPoint> m_TrailPoints;
    Vector3 m_LastSwordTipPosition;

    float m_TrailLifetime;
    float m_TrailWidth;
    float m_MinDistance;
    int m_MaxTrailPoints;
    bool m_IsEnabled;

    std::vector<VERTEX_3D> m_Vertices;
    std::vector<unsigned int> m_Indices;

public:
    void Init();
    void Draw();
    void Update();
    void Release();

    void SetEnabled(bool enabled) { m_IsEnabled = enabled; }
    void SetTrailProperties(float lifetime, float width, float minDistance = 0.1f);
    void UpdateSwordPosition(const Vector3& swordTipPosition);
    void ClearTrail();

private:
    void AddTrailPoint(const Vector3& position);
    void UpdateTrailPoints();
    void GenerateTrailMesh();
    void CreateShaders();
    void CreateBlendState();
    Vector3 CalculateSwordTipPosition(const Vector3& swordPos, const Vector3& swordRotation);
};
