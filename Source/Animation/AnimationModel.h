#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
using namespace DirectX;
#include "FrameWork\renderer.h"
#include <unordered_map>

#include "assimp/cimport.h"
#include "assimp/scene.h"
#include "assimp/postprocess.h"
#include "assimp/matrix4x4.h"
#pragma comment (lib, "lib/assimp-vc143-mt.lib")

#include "FrameWork\component.h"

#define MAX_BONES 256
#define MAX_BONES_PER_VERTEX 4


struct GPU_VERTEX_3D
{
	XMFLOAT3 Position;
	XMFLOAT3 Normal;
	XMFLOAT4 Diffuse;
	XMFLOAT2 TexCoord;
	UINT BoneIndices[MAX_BONES_PER_VERTEX];
	float BoneWeights[MAX_BONES_PER_VERTEX];
};


//変形後頂点構造体
struct DEFORM_VERTEX
{
	aiVector3D Position;
	aiVector3D Normal;
	int				BoneNum;
	std::string		BoneName[4];//本来はボーンインデックスで管理するべき
	float			BoneWeight[4];
};

//ボーン構造体
struct BONE
{
	aiMatrix4x4 Matrix;
	aiMatrix4x4 AnimationMatrix;
	aiMatrix4x4 OffsetMatrix;
};

class AnimationModel : public Component
{
private:
	const aiScene* m_AiScene = nullptr;
	std::unordered_map<std::string, const aiScene*> m_Animation;
	std::unordered_map<std::string, BONE> m_Bone;//ボーンデータ（名前で参照）
	std::unordered_map<std::string, ID3D11ShaderResourceView*> m_Texture;

	ID3D11Buffer**	m_VertexBuffer;
	ID3D11Buffer**	m_IndexBuffer;

	std::vector<DEFORM_VERTEX>* m_DeformVertex;//変形後頂点データ

	// GPU members
	ID3D11Buffer* m_BoneConstantBuffer = nullptr;
	int m_BoneCount = 0;

	// GPU shader
	ID3D11VertexShader* m_VertexShader = nullptr;
	ID3D11PixelShader* m_PixelShader = nullptr;
	ID3D11InputLayout* m_VertexLayout = nullptr;

	std::unordered_map<std::string, int> m_BoneIndexMap;

	bool m_UseHybridVertexBuffer = true;
	bool m_IgnoreRootMotion;
public:
	using Component::Component;

	void Load( const char *FileName );
	void LoadAnimation( const char *FileName, const char *Name );
	void Uninit() override;
	void Update(const char *AnimationName1, int Frame1,
		const char* AnimationName2, int Frame2,float BlenderRate);
	void Update(const char* AnimationName1, int Frame1);

	void Draw() override;


	void EnableGPUAnimation(bool enable) { m_UseHybridVertexBuffer = enable; }
	bool IsUsingHybridMode() const { return m_UseHybridVertexBuffer; }

	int GetAnimationFrameCount(const char* animationName) const;

	float GetAnimationDuration(const char* animationName) const;

	float GetAnimationFPS(const char* animationName) const;

	void PrintAllAnimationInfo() const;
	void SetIgnoreRootMotion(bool ignore) { m_IgnoreRootMotion = ignore; }
	bool IsIgnoringRootMotion() const { return m_IgnoreRootMotion; }
private:
	void CreateBone(aiNode* Node);
	void UpdateBoneMatrix(aiNode* Node, aiMatrix4x4 Matrix);

	//GPU animation 
	void InitGPUResources();
	void CreateBoneConstantBuffer();
	void CreateGPUVertexBuffer(aiMesh* mesh, int meshIndex);
	void LoadGPUShaders();
	void UpdateGPUBoneMatrices();

	void CreateStandardVertexBuffer(aiMesh* mesh, int meshIndex);
	void UpdateStandardVertexBuffers();

	void DrawWithCPUAnimation();
	void DrawWithGPUShaders();
};