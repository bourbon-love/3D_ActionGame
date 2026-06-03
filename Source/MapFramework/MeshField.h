#pragma once


#include "FrameWork\gameObject.h"
#include "FrameWork\renderer.h"

enum class AreaType;
enum class RoomType;

class MeshField : public GameObject
{

private:
	VERTEX_3D			m_Vertex[21][21]{};

	ID3D11Buffer*				m_VertexBuffer{};
	ID3D11Buffer*				m_IndexBuffer{};
	ID3D11ShaderResourceView*	m_Texture{};
	ID3D11ShaderResourceView*	m_SoliTexture{};

	ID3D11ShaderResourceView* m_RoomTextures[4]{}; 

	ID3D11ShaderResourceView* m_CurrentTexture{};  
	AreaType m_CurrentRoomType;


	ID3D11VertexShader* m_VertexShader;
	ID3D11InputLayout* m_VertexLayout;
	ID3D11PixelShader* m_PixelShader;

public:
	void Init() override;
	void Release() override;
	void Update() override;
	void Draw() override;
	void GenerateProceduralTerrain(AreaType roomType);
	float GetHeight(Vector3 Position);
	void LoadRoomTextures();
	void SetRoomTexture(AreaType roomType);
};