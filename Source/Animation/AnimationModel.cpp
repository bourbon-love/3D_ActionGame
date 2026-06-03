#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "Animation\animationModel.h"
#include <d3dcompiler.h>


void AnimationModel::Load(const char* FileName)
{
	printf("=== AnimationModel::Load() START ===\n");

	const std::string modelPath(FileName);
	m_IgnoreRootMotion = false;
	m_AiScene = aiImportFile(FileName, aiProcessPreset_TargetRealtime_MaxQuality | aiProcess_ConvertToLeftHanded);
	assert(m_AiScene);

	m_VertexBuffer = new ID3D11Buffer * [m_AiScene->mNumMeshes];
	m_IndexBuffer = new ID3D11Buffer * [m_AiScene->mNumMeshes];

	CreateBoneConstantBuffer();
	CreateBone(m_AiScene->mRootNode);

	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		aiMesh* mesh = m_AiScene->mMeshes[m];

		// 根据模式选择顶点缓冲区类型
		if (m_UseHybridVertexBuffer)
		{
			printf("Creating hybrid vertex buffer (with bone data)\n");
			LoadGPUShaders();
			//CreateHybridVertexBuffer(mesh, m);
			CreateGPUVertexBuffer(mesh, m);
		}
		else
		{
			printf("Creating standard vertex buffer (CPU compatible)\n");
			CreateStandardVertexBuffer(mesh, m);
		}

		// 索引缓冲区创建（保持不变）
		{
			unsigned int* index = new unsigned int[mesh->mNumFaces * 3];

			for (unsigned int f = 0; f < mesh->mNumFaces; f++)
			{
				const aiFace* face = &mesh->mFaces[f];
				assert(face->mNumIndices == 3);

				index[f * 3 + 0] = face->mIndices[0];
				index[f * 3 + 1] = face->mIndices[1];
				index[f * 3 + 2] = face->mIndices[2];
			}

			D3D11_BUFFER_DESC bd;
			ZeroMemory(&bd, sizeof(bd));
			bd.Usage = D3D11_USAGE_DEFAULT;
			bd.ByteWidth = sizeof(unsigned int) * mesh->mNumFaces * 3;
			bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
			bd.CPUAccessFlags = 0;

			D3D11_SUBRESOURCE_DATA sd;
			ZeroMemory(&sd, sizeof(sd));
			sd.pSysMem = index;

			Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_IndexBuffer[m]);

			delete[] index;
		}
	}

	// 重新启用CPU变形数据结构
	m_DeformVertex = new std::vector<DEFORM_VERTEX>[m_AiScene->mNumMeshes];

	m_BoneIndexMap.clear();
	// 初始化变形顶点数据
	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		aiMesh* mesh = m_AiScene->mMeshes[m];

		for (unsigned int v = 0; v < mesh->mNumVertices; v++)
		{
			DEFORM_VERTEX deformVertex;
			deformVertex.Position = mesh->mVertices[v];
			deformVertex.Normal = mesh->mNormals[v];
			deformVertex.BoneNum = 0;

			for (unsigned int b = 0; b < 4; b++)
			{
				deformVertex.BoneName[b] = "";
				deformVertex.BoneWeight[b] = 0.0f;
			}

			m_DeformVertex[m].push_back(deformVertex);
		}

		// 骨骼数据初始化
		for (unsigned int b = 0; b < mesh->mNumBones; b++)
		{
			aiBone* bone = mesh->mBones[b];
			std::string boneName = bone->mName.C_Str();

			// 为混合模式创建骨骼索引映射
			if (m_BoneIndexMap.find(boneName) == m_BoneIndexMap.end())
			{
				int newIndex = (int)m_BoneIndexMap.size();
				m_BoneIndexMap[boneName] = newIndex;

			}

			m_Bone[boneName].OffsetMatrix = bone->mOffsetMatrix;

			for (unsigned int w = 0; w < bone->mNumWeights; w++)
			{
				aiVertexWeight weight = bone->mWeights[w];

				int num = m_DeformVertex[m][weight.mVertexId].BoneNum;

				m_DeformVertex[m][weight.mVertexId].BoneWeight[num] = weight.mWeight;
				m_DeformVertex[m][weight.mVertexId].BoneName[num] = boneName;
				m_DeformVertex[m][weight.mVertexId].BoneNum++;

				assert(m_DeformVertex[m][weight.mVertexId].BoneNum <= 4);
			}
		}
	}

	// 纹理加载（保持不变）
	for (int i = 0; i < m_AiScene->mNumTextures; i++)
	{
		aiTexture* aitexture = m_AiScene->mTextures[i];

		ID3D11ShaderResourceView* texture;

		TexMetadata metadata;
		ScratchImage image;
		LoadFromWICMemory(aitexture->pcData, aitexture->mWidth, WIC_FLAGS_NONE, &metadata, image);
		CreateShaderResourceView(Renderer::GetDevice(), image.GetImages(), image.GetImageCount(), metadata, &texture);
		assert(texture);

		m_Texture[aitexture->mFilename.data] = texture;
	}

}

void AnimationModel::LoadAnimation( const char *FileName, const char *Name )
{

	m_Animation[Name] = aiImportFile(FileName, aiProcess_ConvertToLeftHanded);
	assert(m_Animation[Name]);

}



void AnimationModel::CreateBone(aiNode* node)
{
	BONE bone;

	m_Bone[node->mName.C_Str()] = bone;

	for (unsigned int n = 0; n < node->mNumChildren; n++)
	{
		CreateBone(node->mChildren[n]);
	}

}


void AnimationModel::Uninit()
{
	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		m_VertexBuffer[m]->Release();
		m_IndexBuffer[m]->Release();
	}

	delete[] m_VertexBuffer;
	delete[] m_IndexBuffer;

	// 清理CPU变形数据
	delete[] m_DeformVertex;

	for (std::pair<const std::string, ID3D11ShaderResourceView*> pair : m_Texture)
	{
		pair.second->Release();
	}

	aiReleaseImport(m_AiScene);

	for (std::pair<const std::string, const aiScene*> pair : m_Animation)
	{
		aiReleaseImport(pair.second);
	}

	if (m_BoneConstantBuffer)
		m_BoneConstantBuffer->Release();
}
void AnimationModel::Update(const char* AnimationName1, int Frame1,
	const char* AnimationName2, int Frame2, float BlendRate)
{
	// 参数检查
	if (m_Animation.count(AnimationName1) == 0) return;
	if (!m_Animation[AnimationName1]->HasAnimations()) return;
	if (m_Animation.count(AnimationName2) == 0) return;
	if (!m_Animation[AnimationName2]->HasAnimations()) return;

	aiAnimation* animation1 = m_Animation[AnimationName1]->mAnimations[0];
	aiAnimation* animation2 = m_Animation[AnimationName2]->mAnimations[0];

	// 对每个骨骼进行插值混合
	for (auto& pair : m_Bone)
	{
		BONE* bone = &m_Bone[pair.first];
		std::string boneName = pair.first;

		// 从动画1获取姿态
		aiNodeAnim* nodeAnim1 = nullptr;
		for (unsigned int c = 0; c < animation1->mNumChannels; c++)
		{
			if (animation1->mChannels[c]->mNodeName == aiString(boneName))
			{
				nodeAnim1 = animation1->mChannels[c];
				break;
			}
		}

		// 从动画2获取姿态
		aiNodeAnim* nodeAnim2 = nullptr;
		for (unsigned int c = 0; c < animation2->mNumChannels; c++)
		{
			if (animation2->mChannels[c]->mNodeName == aiString(boneName))
			{
				nodeAnim2 = animation2->mChannels[c];
				break;
			}
		}

		aiQuaternion rot1, rot2;
		aiVector3D pos1, pos2;

		// 获取动画1的姿态
		if (nodeAnim1)
		{
			int f = Frame1 % nodeAnim1->mNumRotationKeys;
			rot1 = nodeAnim1->mRotationKeys[f].mValue;
			f = Frame1 % nodeAnim1->mNumPositionKeys;
			pos1 = nodeAnim1->mPositionKeys[f].mValue;
		}
		else
		{
			rot1 = aiQuaternion();  // 单位四元数
			pos1 = aiVector3D(0, 0, 0);
		}

		// 获取动画2的姿态
		if (nodeAnim2)
		{
			int f = Frame2 % nodeAnim2->mNumRotationKeys;
			rot2 = nodeAnim2->mRotationKeys[f].mValue;
			f = Frame2 % nodeAnim2->mNumPositionKeys;
			pos2 = nodeAnim2->mPositionKeys[f].mValue;
		}
		else
		{
			rot2 = aiQuaternion();
			pos2 = aiVector3D(0, 0, 0);
		}

		// 使用BlendRate进行插值
		aiQuaternion finalRot;
		aiVector3D finalPos;

		// 四元数球面线性插值(Slerp)
		aiQuaternion::Interpolate(finalRot, rot1, rot2, BlendRate);

		// 位置线性插值(Lerp)
		finalPos = pos1 + (pos2 - pos1) * BlendRate;

		// 构建最终动画矩阵
		bone->AnimationMatrix = aiMatrix4x4(aiVector3D(1.0f, 1.0f, 1.0f), finalRot, finalPos);
	}

	// 更新骨骼矩阵
	aiMatrix4x4 rootMatrix = aiMatrix4x4(
		aiVector3D(1.0f, 1.0f, 1.0f),
		aiQuaternion((float)AI_MATH_PI, 0.0f, 0.0f),
		aiVector3D(0.0f, 0.0f, 0.0f)
	);

	UpdateBoneMatrix(m_AiScene->mRootNode, rootMatrix);
	UpdateGPUBoneMatrices();
}

void AnimationModel::Update(const char* AnimationName1, int Frame1)
{

	if (m_Animation.count(AnimationName1) == 0)
		return;

	if (!m_Animation[AnimationName1]->HasAnimations())
		return;

	// 动画矩阵计算
	aiAnimation* animation = m_Animation[AnimationName1]->mAnimations[0];

	for (auto pair : m_Bone)
	{
		BONE* bone = &m_Bone[pair.first];

		aiNodeAnim* nodeAnim = nullptr;

		for (unsigned int c = 0; c < animation->mNumChannels; c++)
		{
			if (animation->mChannels[c]->mNodeName == aiString(pair.first))
			{
				nodeAnim = animation->mChannels[c];
				break;
			}
		}

		aiQuaternion rot;
		aiVector3D pos;
		int f;

		if (nodeAnim)
		{
			f = Frame1 % nodeAnim->mNumRotationKeys;
			rot = nodeAnim->mRotationKeys[f].mValue;

			f = Frame1 % nodeAnim->mNumPositionKeys;
			pos = nodeAnim->mPositionKeys[f].mValue;
		}

		bone->AnimationMatrix = aiMatrix4x4(aiVector3D(1.0f, 1.0f, 1.0f), rot, pos);
	}

	// 递归更新骨骼
	aiMatrix4x4 rootMatrix = aiMatrix4x4(aiVector3D(1.0f, 1.0f, 1.0f),
		aiQuaternion((float)AI_MATH_PI, 0.0f, 0.0f), aiVector3D(0.0f, 0.0f, 0.0f));

	UpdateBoneMatrix(m_AiScene->mRootNode, rootMatrix);
	
	if (m_UseHybridVertexBuffer)
	{
		//UpdateHybridVertexBuffers();
		UpdateGPUBoneMatrices();

	}
	else
	{
		printf("=== Standard mode: CPU animation ===\n");
		UpdateStandardVertexBuffers();
	}
}


void AnimationModel::UpdateBoneMatrix(aiNode* node, aiMatrix4x4 matrix)
{
	BONE* bone = &m_Bone[node->mName.C_Str()];
	std::string nodeName = node->mName.C_Str();

	aiMatrix4x4 animMatrix = bone->AnimationMatrix;

	if (m_IgnoreRootMotion && nodeName == "mixamorig:Hips") {
		float origX = animMatrix.a4;
		float origZ = animMatrix.c4;

		animMatrix.a4 = 0.0f;  // X = 0
		animMatrix.c4 = 0.0f;  // Z = 0

	}

	aiMatrix4x4 worldMatrix = matrix * animMatrix;
	bone->Matrix = worldMatrix * bone->OffsetMatrix;

	for (unsigned int n = 0; n < node->mNumChildren; n++)
	{
		UpdateBoneMatrix(node->mChildren[n], worldMatrix);
	}
}
void AnimationModel::InitGPUResources()
{
	CreateBoneConstantBuffer();

	LoadGPUShaders();
}

void AnimationModel::CreateBoneConstantBuffer()
{
	D3D11_BUFFER_DESC bd;
	ZeroMemory(&bd, sizeof(bd));
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(XMMATRIX) * 256;  
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	Renderer::GetDevice()->CreateBuffer(&bd, nullptr, &m_BoneConstantBuffer);

	printf("GPU bone constant buffer created\n");
}



void AnimationModel::CreateGPUVertexBuffer(aiMesh* mesh, int meshIndex)
{
	GPU_VERTEX_3D* vertex = new GPU_VERTEX_3D[mesh->mNumVertices];
	// 初始化基础顶点数据
	for (unsigned int v = 0; v < mesh->mNumVertices; v++)
	{
		vertex[v].Position = XMFLOAT3(mesh->mVertices[v].x, mesh->mVertices[v].y, mesh->mVertices[v].z);
		vertex[v].Normal = XMFLOAT3(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z);
		vertex[v].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

		// 处理纹理坐标
		if (mesh->mTextureCoords[0])
		{
			vertex[v].TexCoord = XMFLOAT2(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y);
		}
		else
		{
			vertex[v].TexCoord = XMFLOAT2(0.0f, 0.0f);
		}

		// 初始化骨骼数据
		for (int b = 0; b < MAX_BONES_PER_VERTEX; b++)
		{
			vertex[v].BoneIndices[b] = 0;
			vertex[v].BoneWeights[b] = 0.0f;
		}
	}

	// 处理骨骼权重数据
	for (unsigned int b = 0; b < mesh->mNumBones; b++)
	{
		aiBone* bone = mesh->mBones[b];
		std::string boneName = bone->mName.C_Str();

		// 为骨骼分配索引
		if (m_BoneIndexMap.find(boneName) == m_BoneIndexMap.end())
		{
			m_BoneIndexMap[boneName] = m_BoneCount++;
			assert(m_BoneCount <= MAX_BONES);
		}

		int boneIndex = m_BoneIndexMap[boneName];
		m_Bone[boneName].OffsetMatrix = bone->mOffsetMatrix;

		// 为受影响的顶点分配骨骼权重
		for (unsigned int w = 0; w < bone->mNumWeights; w++)
		{
			aiVertexWeight weight = bone->mWeights[w];
			UINT vertexId = weight.mVertexId;

			// 找到空闲槽位
			for (int slot = 0; slot < MAX_BONES_PER_VERTEX; slot++)
			{
				if (vertex[vertexId].BoneWeights[slot] == 0.0f)
				{
					vertex[vertexId].BoneIndices[slot] = boneIndex;
					vertex[vertexId].BoneWeights[slot] = weight.mWeight;
					break;
				}
			}
		}
	}

	// 标准化骨骼权重
	for (unsigned int v = 0; v < mesh->mNumVertices; v++)
	{
		float totalWeight = vertex[v].BoneWeights[0] + vertex[v].BoneWeights[1] +
			vertex[v].BoneWeights[2] + vertex[v].BoneWeights[3];

		if (totalWeight > 0.001f)
		{
			vertex[v].BoneWeights[0] /= totalWeight;
			vertex[v].BoneWeights[1] /= totalWeight;
			vertex[v].BoneWeights[2] /= totalWeight;
			vertex[v].BoneWeights[3] /= totalWeight;
		}
		else
		{
			// 没有骨骼影响，设置默认值
			vertex[v].BoneIndices[0] = 0;
			vertex[v].BoneWeights[0] = 1.0f;
		}
	}

	// 创建静态顶点缓冲区
	D3D11_BUFFER_DESC bd;
	ZeroMemory(&bd, sizeof(bd));
	bd.Usage = D3D11_USAGE_DEFAULT;  // 静态缓冲区
	bd.ByteWidth = sizeof(GPU_VERTEX_3D) * mesh->mNumVertices;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = 0;  // 不需要CPU访问

	D3D11_SUBRESOURCE_DATA sd;
	ZeroMemory(&sd, sizeof(sd));
	sd.pSysMem = vertex;

	Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer[meshIndex]);

	delete[] vertex;
}

void AnimationModel::LoadGPUShaders()
{
    Renderer::CreateGPUAnimationVertexShader(&m_VertexShader, &m_VertexLayout, "BoneAnimationVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "BoneAnimationPS.cso");
	printf("GPU shaders loaded successfully\n");
 
}

void AnimationModel::UpdateGPUBoneMatrices()
{
	if (!m_BoneConstantBuffer)
		return;

	D3D11_MAPPED_SUBRESOURCE ms;
	Renderer::GetDeviceContext()->Map(m_BoneConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms);

	XMMATRIX* boneMatrices = (XMMATRIX*)ms.pData;

	for (int i = 0; i < 256; i++)
	{
		boneMatrices[i] = XMMatrixIdentity();
	}

	for (auto& pair : m_BoneIndexMap) {
		std::string boneName = pair.first;
		int boneIndex = pair.second;

		if (boneIndex < 256 && m_Bone.find(boneName) != m_Bone.end()) {
			aiMatrix4x4 aiMat = m_Bone[boneName].Matrix;

			XMMATRIX xmMat = XMMatrixSet(
				aiMat.a1, aiMat.b1, aiMat.c1, aiMat.d1,
				aiMat.a2, aiMat.b2, aiMat.c2, aiMat.d2,
				aiMat.a3, aiMat.b3, aiMat.c3, aiMat.d3,
				aiMat.a4, aiMat.b4, aiMat.c4, aiMat.d4
			);

			boneMatrices[boneIndex] = XMMatrixTranspose(xmMat);

			if (m_IgnoreRootMotion && boneName.find("mixamorig:") != std::string::npos) {
				float* matrixData = (float*)&boneMatrices[boneIndex];
				matrixData[12] = 0.0f;  // X = 0
				matrixData[14] = 0.0f;  // Z = 0
			}
		}
	}
	

	Renderer::GetDeviceContext()->Unmap(m_BoneConstantBuffer, 0);
}
void AnimationModel::CreateStandardVertexBuffer(aiMesh* mesh, int meshIndex)
{
	VERTEX_3D* vertex = new VERTEX_3D[mesh->mNumVertices];

	for (unsigned int v = 0; v < mesh->mNumVertices; v++)
	{
		vertex[v].Position = XMFLOAT3(mesh->mVertices[v].x, mesh->mVertices[v].y, mesh->mVertices[v].z);
		vertex[v].Normal = XMFLOAT3(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z);
		vertex[v].TexCoord = XMFLOAT2(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y);
		vertex[v].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	}

	D3D11_BUFFER_DESC bd;
	ZeroMemory(&bd, sizeof(bd));
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.ByteWidth = sizeof(VERTEX_3D) * mesh->mNumVertices;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	D3D11_SUBRESOURCE_DATA sd;
	ZeroMemory(&sd, sizeof(sd));
	sd.pSysMem = vertex;

	Renderer::GetDevice()->CreateBuffer(&bd, &sd, &m_VertexBuffer[meshIndex]);

	delete[] vertex;
}


void AnimationModel::UpdateStandardVertexBuffers()
{
	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		aiMesh* mesh = m_AiScene->mMeshes[m];

		D3D11_MAPPED_SUBRESOURCE ms;
		Renderer::GetDeviceContext()->Map(m_VertexBuffer[m], 0,
			D3D11_MAP_WRITE_DISCARD, 0, &ms);

		VERTEX_3D* vertex = (VERTEX_3D*)ms.pData;

		for (unsigned int v = 0; v < mesh->mNumVertices; v++)
		{
			DEFORM_VERTEX* deformVertex = &m_DeformVertex[m][v];

			aiMatrix4x4 matrix[4];

			matrix[0] = m_Bone[deformVertex->BoneName[0]].Matrix;
			matrix[1] = m_Bone[deformVertex->BoneName[1]].Matrix;
			matrix[2] = m_Bone[deformVertex->BoneName[2]].Matrix;
			matrix[3] = m_Bone[deformVertex->BoneName[3]].Matrix;

			aiMatrix4x4 outMatrix;
			outMatrix = matrix[0] * deformVertex->BoneWeight[0]
				+ matrix[1] * deformVertex->BoneWeight[1]
				+ matrix[2] * deformVertex->BoneWeight[2]
				+ matrix[3] * deformVertex->BoneWeight[3];

			deformVertex->Position = mesh->mVertices[v];
			deformVertex->Position *= outMatrix;

			// 法线变换
			outMatrix.a4 = 0.0f;
			outMatrix.b4 = 0.0f;
			outMatrix.c4 = 0.0f;

			deformVertex->Normal = mesh->mNormals[v];
			deformVertex->Normal *= outMatrix;

			// 写入标准顶点缓冲区
			vertex[v].Position.x = deformVertex->Position.x;
			vertex[v].Position.y = deformVertex->Position.y;
			vertex[v].Position.z = deformVertex->Position.z;

			vertex[v].Normal.x = deformVertex->Normal.x;
			vertex[v].Normal.y = deformVertex->Normal.y;
			vertex[v].Normal.z = deformVertex->Normal.z;

			vertex[v].TexCoord.x = mesh->mTextureCoords[0][v].x;
			vertex[v].TexCoord.y = mesh->mTextureCoords[0][v].y;

			vertex[v].Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
		}

		Renderer::GetDeviceContext()->Unmap(m_VertexBuffer[m], 0);
	}
}

void AnimationModel::Draw()
{
	if (m_UseHybridVertexBuffer)
	{
		DrawWithGPUShaders();
	}
	else
	{
		DrawWithCPUAnimation();
	}
}

void AnimationModel::DrawWithCPUAnimation()
{

	// 设置图元拓扑
	Renderer::GetDeviceContext()->IASetPrimitiveTopology(
		D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// 材质设置
	MATERIAL material;
	ZeroMemory(&material, sizeof(material));
	material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	material.Ambient = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	material.TextureEnable = true;
	Renderer::SetMaterial(material);

	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		aiMesh* mesh = m_AiScene->mMeshes[m];

		// 材质设置
		aiString texture;
		aiColor3D diffuse;
		float opacity;

		aiMaterial* aimaterial = m_AiScene->mMaterials[mesh->mMaterialIndex];
		aimaterial->GetTexture(aiTextureType_DIFFUSE, 0, &texture);
		aimaterial->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
		aimaterial->Get(AI_MATKEY_OPACITY, opacity);

		if (texture == aiString(""))
		{
			material.TextureEnable = false;
		}
		else
		{
			if (m_Texture.find(texture.data) != m_Texture.end())
			{
				Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture[texture.data]);
				material.TextureEnable = true;
			}
		}

		material.Diffuse = XMFLOAT4(diffuse.r, diffuse.g, diffuse.b, opacity);
		material.Ambient = material.Diffuse;
		Renderer::SetMaterial(material);

		// CPU模式使用标准顶点大小
		UINT stride = sizeof(VERTEX_3D);
		UINT offset = 0;
		Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer[m], &stride, &offset);
		Renderer::GetDeviceContext()->IASetIndexBuffer(m_IndexBuffer[m], DXGI_FORMAT_R32_UINT, 0);

		// 绘制
		Renderer::GetDeviceContext()->DrawIndexed(mesh->mNumFaces * 3, 0, 0);
	}
}

void AnimationModel::DrawWithGPUShaders()
{
	//printf("=== GPU Animation Mode ===\n");

	// 设置图元拓扑
	Renderer::GetDeviceContext()->IASetPrimitiveTopology(
		D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// 使用GPU着色器
	Renderer::GetDeviceContext()->IASetInputLayout(m_VertexLayout);
	Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);
	Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);

	// 绑定骨骼矩阵到着色器
	Renderer::GetDeviceContext()->VSSetConstantBuffers(5, 1, &m_BoneConstantBuffer);

	// 材质设置
	MATERIAL material;
	ZeroMemory(&material, sizeof(material));
	material.Diffuse = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	material.Ambient = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	material.TextureEnable = true;
	Renderer::SetMaterial(material);

	for (unsigned int m = 0; m < m_AiScene->mNumMeshes; m++)
	{
		aiMesh* mesh = m_AiScene->mMeshes[m];

		// 材质设置
		aiString texture;
		aiColor3D diffuse;
		float opacity;

		aiMaterial* aimaterial = m_AiScene->mMaterials[mesh->mMaterialIndex];
		aimaterial->GetTexture(aiTextureType_DIFFUSE, 0, &texture);
		aimaterial->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
		aimaterial->Get(AI_MATKEY_OPACITY, opacity);

		if (texture == aiString(""))
		{
			material.TextureEnable = false;
		}
		else
		{
			if (m_Texture.find(texture.data) != m_Texture.end())
			{
				Renderer::GetDeviceContext()->PSSetShaderResources(0, 1, &m_Texture[texture.data]);
				material.TextureEnable = true;
			}
		}

		material.Diffuse = XMFLOAT4(diffuse.r, diffuse.g, diffuse.b, opacity);
		material.Ambient = material.Diffuse;
		Renderer::SetMaterial(material);

		// GPU模式使用混合顶点大小
		UINT stride = sizeof(GPU_VERTEX_3D);
		UINT offset = 0;
		Renderer::GetDeviceContext()->IASetVertexBuffers(0, 1, &m_VertexBuffer[m], &stride, &offset);
		Renderer::GetDeviceContext()->IASetIndexBuffer(m_IndexBuffer[m], DXGI_FORMAT_R32_UINT, 0);

		// 绘制
		Renderer::GetDeviceContext()->DrawIndexed(mesh->mNumFaces * 3, 0, 0);
	}
}
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
//动画信息查询接口实现
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

int AnimationModel::GetAnimationFrameCount(const char* animationName) const {
	// 检查动画是否存在
	auto it = m_Animation.find(animationName);
	if (it == m_Animation.end()) {
		printf("[AnimationModel] WARNING: Animation '%s' not found!\n", animationName);
		return 0;
	}

	const aiScene* scene = it->second;
	if (!scene || !scene->HasAnimations()) {
		printf("[AnimationModel] WARNING: Animation '%s' has no animation data!\n", animationName);
		return 0;
	}

	aiAnimation* anim = scene->mAnimations[0];

	// 使用第一个通道的关键帧数量（通常所有通道帧数相同）
	if (anim->mNumChannels > 0) {
		return anim->mChannels[0]->mNumRotationKeys;
	}

	return 0;
}

float AnimationModel::GetAnimationDuration(const char* animationName) const {
	// 检查动画是否存在
	auto it = m_Animation.find(animationName);
	if (it == m_Animation.end()) {
		printf("[AnimationModel] WARNING: Animation '%s' not found!\n", animationName);
		return 0.0f;
	}

	const aiScene* scene = it->second;
	if (!scene || !scene->HasAnimations()) {
		printf("[AnimationModel] WARNING: Animation '%s' has no animation data!\n", animationName);
		return 0.0f;
	}

	aiAnimation* anim = scene->mAnimations[0];

	double durationInTicks = anim->mDuration;
	double ticksPerSecond = anim->mTicksPerSecond != 0 ? anim->mTicksPerSecond : 25.0;

	float durationInSeconds = (float)(durationInTicks / ticksPerSecond);

	return durationInSeconds;
}

float AnimationModel::GetAnimationFPS(const char* animationName) const {
	// 检查动画是否存在
	auto it = m_Animation.find(animationName);
	if (it == m_Animation.end()) {
		printf("[AnimationModel] WARNING: Animation '%s' not found!\n", animationName);
		return 30.0f;  // 默认返回30FPS
	}

	const aiScene* scene = it->second;
	if (!scene || !scene->HasAnimations()) {
		printf("[AnimationModel] WARNING: Animation '%s' has no animation data!\n", animationName);
		return 30.0f;
	}

	aiAnimation* anim = scene->mAnimations[0];

	// TicksPerSecond就是FPS
	float fps = (float)(anim->mTicksPerSecond != 0 ? anim->mTicksPerSecond : 25.0);

	return fps;
}

void AnimationModel::PrintAllAnimationInfo() const {
	printf("\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
	printf("  ANIMATION MODEL - LOADED ANIMATIONS\n");
	printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");

	if (m_Animation.empty()) {
		printf("  No animations loaded.\n");
		printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
		return;
	}

	for (const auto& pair : m_Animation) {
		const char* name = pair.first.c_str();
		const aiScene* scene = pair.second;

		if (!scene || !scene->HasAnimations()) {
			printf("  [%s]: No animation data\n", name);
			continue;
		}

		aiAnimation* anim = scene->mAnimations[0];

		double durationInTicks = anim->mDuration;
		double ticksPerSecond = anim->mTicksPerSecond != 0 ? anim->mTicksPerSecond : 25.0;
		float durationInSeconds = (float)(durationInTicks / ticksPerSecond);
		int frameCount = anim->mChannels[0]->mNumRotationKeys;

		printf("  [%s]:\n", name);
		printf("    Duration: %.2f seconds\n", durationInSeconds);
		printf("    Frames: %d\n", frameCount);
		printf("    FPS: %.1f\n", (float)ticksPerSecond);
		printf("    Channels: %d\n\n", anim->mNumChannels);
	}

	printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n\n");
}