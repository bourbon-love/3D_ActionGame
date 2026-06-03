// ========== Terrain.h  ==========
#pragma once
#include "FrameWork\gameObject.h"
#include <string>
#include "TerrainCollider.h"
#include "FrameWork\modelRenderer.h"
#include "MapFramework\TerrainPreloader.h"

class Terrain : public GameObject {
protected:
    ID3D11VertexShader* m_VertexShader;
    ID3D11InputLayout* m_InputLayout;
    ID3D11PixelShader* m_PixelShader;
    ModelRenderer* m_ModelRenderer;
    TerrainCollider* m_Collider;

    //  用于直接渲染的GPU资源
    ID3D11Buffer* m_VertexBuffer;
    ID3D11Buffer* m_IndexBuffer;
    std::vector<SUBSET> m_Subsets;
    bool m_Initialized;
public:
    Terrain();
    void Init() override;
    void InitFromPreloadedData(const BinaryTerrainData& data);  
    void Draw() override;
    void Update() override;
    void Release() override;

    float GetHeightAt(float x, float z);
    float GetHeightDifference(float fromX, float fromZ, float toX, float toZ);
    TerrainCollider* GetCollider() { return m_Collider; }

    void CenterAtOrigin();

    float GetTerrainSizeX();
    float GetTerrainSizeZ();
    float GetTerrainRadius();
    Vector3 GetTerrainWorldCenter();

private:
    void CreateGPUResourcesFromData(const BinaryTerrainData& data);
    void LoadTexturesForSubsets(const BinaryTerrainData& data);
};