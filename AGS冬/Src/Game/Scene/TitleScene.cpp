#include "Game/Scene/TitleScene.h"

#include <vector>
#include "Engine/Core/Resources.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Bounds.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Light.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/GameLayer.h"
#include "Game/Player/PlayerAnimation.h"
#include "Game/Player/PlayerFigure.h"
#include "Game/Title/WaypointPatrol.h"
#include "Game/UI/TitleMenu.h"

namespace
{
	// テレビと床の位置（旧版の (670, 0, 600) cm）
	const Vector3 PROP_POSITION = Vector3(6.7f, 0.0f, 6.0f);

	// カメラの位置と見る点（旧版：見る点 (800, 500, 0)、カメラ = 見る点 + (-550, 0, -900)）
	const Vector3 CAMERA_POSITION = Vector3(2.5f, 5.0f, -9.0f);
	const Vector3 CAMERA_TARGET = Vector3(8.0f, 5.0f, 0.0f);

	// 主人公が回る点（旧版の値。最後の点に着くと最初の点へ戻る。高さは床の上面に合わせる）
	const Vector3 WAYPOINTS[] =
	{
		Vector3(15.1f, 0.0f, 6.0f),
		Vector3(14.2f, 0.0f, 0.7f),
		Vector3(10.2f, 0.0f, -1.5f),
		Vector3(-1.2f, 0.0f, -1.5f),
	};

	// 点光源の位置（旧版の (570, 490, -430) cm）と色
	const Vector3 POINT_LIGHT_POSITION = Vector3(5.7f, 4.9f, -4.3f);
	const Color POINT_LIGHT_COLOR = Color(1.0f, 0.96f, 0.88f);
}

TitleScene::TitleScene()
	: Scene(NAME)
{
}

void TitleScene::OnPreload()
{
	Resources::PreloadModel(TV_MODEL_PATH);
	Resources::PreloadModel(FLOOR_MODEL_PATH);
	PlayerFigure::Preload();
	Resources::PreloadAudioClip(GameAudio::TITLE_BGM_PATH);
	GameAudio::PreloadMenuSounds();
}

void TitleScene::OnLoad()
{
	GameLayer::Setup();

	// 平行光は弱く当てるだけ（明るさは点光源で作る。PointLit の _DirectionalStrength で効き具合を決める）
	GameObject* light = CreateGameObject("Directional Light");
	light->GetTransform()->SetRotation(Quaternion::Euler(50.0f, -20.0f, 0.0f));
	light->AddComponent<Light>();

	MeshRenderer* tv = CreateProp("TV", TV_MODEL_PATH, 0.0f);
	SetScreenGlow(tv);
	MeshRenderer* floor = CreateProp("Floor", FLOOR_MODEL_PATH, FLOOR_EMISSION);

	// 床の上面の高さ（モデルによって原点の位置が違うので、大きさから求める）
	float groundHeight = 0.0f;
	if (const Model* floorModel = floor->GetModel())
	{
		groundHeight = PROP_POSITION.y + floorModel->GetMesh().GetBounds().GetMax().y * CENTIMETER_TO_METER;
	}
	CreateRunner(groundHeight);

	// カメラは動かさない（旧版の FIXED_POINT）
	GameObject* camera = CreateGameObject("Main Camera");
	camera->GetTransform()->SetPosition(CAMERA_POSITION);
	camera->GetTransform()->SetRotation(Quaternion::LookRotation((CAMERA_TARGET - CAMERA_POSITION).Normalized(), Vector3::UP));
	Camera* cameraComponent = camera->AddComponent<Camera>();
	cameraComponent->SetBackgroundColor(Color::BLACK);
	cameraComponent->SetFieldOfView(CAMERA_FIELD_OF_VIEW);

	GameObject* canvas = CreateGameObject("Canvas");
	TitleMenu::Create(*this, canvas->GetTransform());
	GameAudio::CreateBgm(*this, GameAudio::TITLE_BGM_PATH);
}

MeshRenderer* TitleScene::CreateProp(const char* name, const char* modelPath, float emission)
{
	GameObject* prop = CreateGameObject(name);
	prop->SetLayer(GameLayer::STAGE);
	prop->GetTransform()->SetPosition(PROP_POSITION);
	MeshRenderer* renderer = prop->AddComponent<MeshRenderer>(modelPath);
	renderer->SetImportScale(CENTIMETER_TO_METER);
	renderer->SetShader(POINT_LIT_SHADER_NAME);
	for (int i = 0; i < renderer->GetMaterialCount(); ++i)
	{
		Material& material = renderer->GetMaterial(i);
		material.SetVector("_PointLightPosition", POINT_LIGHT_POSITION.x, POINT_LIGHT_POSITION.y, POINT_LIGHT_POSITION.z);
		const Color lightColor = POINT_LIGHT_COLOR * POINT_LIGHT_INTENSITY;
		material.SetColor("_PointLightColor", lightColor);
		material.SetVector("_PointLightAttenuation", 0.0f, POINT_LIGHT_ATTENUATION, 0.0f);
		material.SetFloat("_PointLightRange", POINT_LIGHT_RANGE);
		material.SetFloat("_Emission", emission);
	}
	return renderer;
}

void TitleScene::CreateRunner(float groundHeight)
{
	std::vector<Vector3> waypoints;
	for (const Vector3& point : WAYPOINTS)
	{
		waypoints.push_back(Vector3(point.x, groundHeight, point.z));
	}

	GameObject* runner = CreateGameObject("Title Runner");
	runner->SetLayer(GameLayer::PLAYER);
	runner->GetTransform()->SetPosition(waypoints[0]);

	// 旧版はモデルを 2.5 倍にしていた。モデルは cm 単位なので、元の高さ × 2.5 を m に直す
	float height = PlayerFigure::DEFAULT_HEIGHT * PLAYER_SCALE;
	if (const Model* model = Resources::LoadModel(PlayerFigure::MODEL_PATH))
	{
		height = model->GetMesh().GetBounds().GetSize().y * PLAYER_SCALE * CENTIMETER_TO_METER;
	}
	MeshRenderer* renderer = PlayerFigure::Create(*this, runner, height);
	renderer->SetShader(PLAYER_SHADER_NAME);

	runner->GetComponent<PlayerAnimation>()->PlayOverride(PLAYER_MOTION::RUN);
	runner->AddComponent<WaypointPatrol>(waypoints, PLAYER_RUN_SPEED);
}

void TitleScene::SetScreenGlow(MeshRenderer* tv)
{
	// テレビの画面のマテリアルだけ自分で光らせる（ついているテレビに見せる。ロゴが暗いと何のゲームか分からない）
	const Model* model = tv->GetModel();
	if (model == nullptr)
	{
		return;
	}
	for (int i = 0; i < model->GetMaterialCount(); ++i)
	{
		if (model->GetMaterialName(i) == TV_SCREEN_MATERIAL_NAME)
		{
			tv->GetMaterial(i).SetFloat("_Emission", TV_SCREEN_EMISSION);
			return;
		}
	}
	Debug::LogWarning(std::string("テレビの画面のマテリアルが見つかりません: ") + TV_SCREEN_MATERIAL_NAME);
}
