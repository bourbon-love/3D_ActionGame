#include "TerrainOBJ\skyDome.h"
#include "Enemy\enemy.h"
#include "FrameWork\main.h"
#include "FrameWork\renderer.h"
#include "FrameWork\player.h"
#include "FrameWork\manager.h"
#include "FrameWork\polygon.h"
#include "FrameWork\modelRenderer.h"
#include "FrameWork\input.h"
#include "FrameWork\camera.h"
#include <cstdlib>
#include <cmath>
#include "Scene\scene.h"
#include "Animation\animationModel.h"


void Sky::Init() {

	m_ModelRenderer = new ModelRenderer();
	m_ModelRenderer->Load("asset\\model\\sky.obj");
	//m_ModelRenderer->Load("asset\\model\\afh001.fbx");

	//m_AnimationModel = new AnimationModel();
	//m_AnimationModel->Load("asset\\model\\afh001.fbx");


	// シェーダー読み込み
	Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "unlitTextureVS.cso");
	Renderer::CreatePixelShader(&m_PixelShader, "unlitTexturePS.cso");

	
}

void Sky::Draw() {

	Renderer::GetDeviceContext()->IASetInputLayout(m_InputLayout);

	Renderer::GetDeviceContext()->VSSetShader(m_VertexShader, nullptr, 0);

	Renderer::GetDeviceContext()->PSSetShader(m_PixelShader, nullptr, 0);


	//Renderer::SetWorldViewProjection2D();

	//マトリクス設定
	XMMATRIX world, scale, rot, trans;
	scale = XMMatrixScaling(m_Scale.x, m_Scale.y, m_Scale.z);
	rot = XMMatrixRotationRollPitchYaw(m_Rotation.x, m_Rotation.y, m_Rotation.z);
	trans = XMMatrixTranslation(m_Position.x, m_Position.y, m_Position.z);
	world = scale * rot * trans;

	Renderer::SetWorldMatrix(world);

	m_ModelRenderer->Draw();
	//m_AnimationModel->Draw();
}

void Sky::Update()
{
	//m_Position += m_Velocity;

	Camera* camera = Manager::GetScene()->GetGameObject<Camera>();

	m_Position = camera->GetPosition();
}

void Sky::Release() {

	delete m_ModelRenderer;
	//delete m_AnimationModel;
	m_InputLayout->Release();
	m_VertexShader->Release();
	m_PixelShader->Release();
}

