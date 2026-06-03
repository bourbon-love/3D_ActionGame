// ========== SimpleLineRenderer.h - 简单线条渲染器 ==========
#pragma once
#include "FrameWork\gameObject.h"
#include <vector>
#include <d3d11.h>
#include <DirectXMath.h>

using namespace DirectX;

struct LineVertex {
    XMFLOAT3 position;
    XMFLOAT3 normal;    
    XMFLOAT4 color;
    XMFLOAT2 texcoord;
};

class SimpleLineRenderer : public GameObject {
private:
    std::vector<LineVertex> m_Lines;
    ID3D11Buffer* m_VertexBuffer;
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;

    static const int MAX_LINES = 10000;

public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    // 添加线条
    void AddLine(Vector3 start, Vector3 end, XMFLOAT4 color = XMFLOAT4(1, 1, 1, 1));
    void AddBox(Vector3 center, Vector3 size, XMFLOAT4 color = XMFLOAT4(1, 0, 0, 1));
    void AddSphere(Vector3 center, float radius, XMFLOAT4 color = XMFLOAT4(0, 1, 0, 1), int segments = 16);
    void AddArc(Vector3 center, Vector3 direction, float radius, float angle, XMFLOAT4 color = XMFLOAT4(0, 0, 1, 1));

    // 清空所有线条
    void Clear();
};