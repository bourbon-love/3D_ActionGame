#pragma once
#include "FrameWork\gameObject.h"

#include <d3d11.h>
#include <DirectXMath.h>
using namespace DirectX;
#include "FrameWork\renderer.h"

class Wave : public GameObject
{

private:

	ID3D11Buffer* m_VertexBuffer{};
	ID3D11Buffer* m_IndexBuffer{};

	ID3D11ShaderResourceView* m_Texture{};
	ID3D11ShaderResourceView* m_EnvTexture{};//ŠÂ‹«mapping

	ID3D11VertexShader* m_VertexShader{};
	ID3D11PixelShader* m_PixelShader{};
	ID3D11InputLayout* m_VertexLayout{};

	ID3D11RasterizerState* m_RasterizerState{};

	ID3D11BlendState* m_BlendState{};
	float m_Opacity{};

	VERTEX_3D m_Vertex[21][21];

	float m_Time{};
	bool m_IsWallMode;
public:
	void Init() override;
	void Release() override;
	void Update() override;
	void Draw() override;

	void SetOpacity(float opacity) {
		m_Opacity = opacity;
		if (m_Opacity < 0.0f) m_Opacity = 0.0f;
		if (m_Opacity > 1.0f) m_Opacity = 1.0f;
	}
	float GetOpacity() const { return m_Opacity; }

	void SetWallMode(bool isWall) { m_IsWallMode = isWall; }
	bool IsWallMode() const { return m_IsWallMode; }
};