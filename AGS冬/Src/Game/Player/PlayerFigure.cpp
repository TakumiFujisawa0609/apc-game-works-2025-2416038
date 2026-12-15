#include "Game/Player/PlayerFigure.h"

#include "Engine/Animation/Animator.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Player/PlayerAnimation.h"

MeshRenderer* PlayerFigure::Create(Scene& scene, GameObject* owner, float height)
{
	GameObject* model = scene.CreateGameObject("Player Model");
	model->SetLayer(owner->GetLayer());
	model->GetTransform()->SetParent(owner->GetTransform(), false);

	MeshRenderer* renderer = model->AddComponent<MeshRenderer>(MODEL_PATH);
	if (const Model* playerModel = renderer->GetModel())
	{
		const float modelHeight = playerModel->GetMesh().GetBounds().GetSize().y;
		if (modelHeight > 0.0f)
		{
			renderer->SetImportScale(height / modelHeight);
		}
	}
	renderer->SetImportRotation(Vector3(0.0f, MODEL_YAW, 0.0f));
	if (renderer->GetMaterialCount() > 0)
	{
		// モデルのマテリアルの色が暗いことがあるので、画像の色をそのまま出す
		Material& material = renderer->GetMaterial(0);
		const int texture = Resources::LoadTexture(TEXTURE_PATH);
		if (texture != -1)
		{
			material.SetTexture(Material::MAIN_TEXTURE, texture);
		}
		material.SetColor(Material::BASE_COLOR, Color::WHITE);
	}

	Animator* animator = model->AddComponent<Animator>();
	owner->AddComponent<PlayerAnimation>(animator);
	return renderer;
}

void PlayerFigure::Preload()
{
	Resources::PreloadModel(MODEL_PATH);
	Resources::PreloadTexture(TEXTURE_PATH);
}
