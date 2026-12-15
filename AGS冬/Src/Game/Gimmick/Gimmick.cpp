#include "Game/Gimmick/Gimmick.h"

#include "Engine/Core/Time.h"
#include "Engine/Math/Bounds.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Physics/CharacterController.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Camera/ThirdPersonCamera.h"
#include "Game/Player/PlayerHealth.h"

namespace
{
	// 向きの表示名
	const char* const DIRECTION_NAMES[] = { "左 → 右", "右 → 左", "手前 → 奥", "奥 → 手前" };
}

Gimmick::Gimmick(const GimmickContext& context)
	: context_(context)
{
}

void Gimmick::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	if (deltaTime <= 0.0f)
	{
		return;
	}
	phaseTime_ += deltaTime;

	switch (phase_)
	{
	case GIMMICK_PHASE::WARNING:
		UpdateWarning(Mathf::Clamp01(phaseTime_ / Mathf::Max(warningTime_, 0.001f)), deltaTime);
		if (phaseTime_ >= warningTime_)
		{
			phase_ = GIMMICK_PHASE::ACTIVE;
			phaseTime_ = 0.0f;
			OnActivate();
		}
		break;

	case GIMMICK_PHASE::ACTIVE:
		UpdateActive(phaseTime_, deltaTime);
		break;

	case GIMMICK_PHASE::FINISH:
	{
		const float progress = Mathf::Clamp01(phaseTime_ / Mathf::Max(finishTime_, 0.001f));
		UpdateFinish(progress, deltaTime);
		if (progress >= 1.0f)
		{
			GetGameObject()->GetScene()->Destroy(GetGameObject());
		}
		break;
	}
	}
}

void Gimmick::Cancel()
{
}

bool Gimmick::UsesPanel(int panelIndex) const
{
	(void)panelIndex;
	return false;
}

GIMMICK_PHASE Gimmick::GetPhase() const
{
	return phase_;
}

Vector3 Gimmick::ToVector(SWEEP_DIRECTION direction)
{
	switch (direction)
	{
	case SWEEP_DIRECTION::POSITIVE_X:
		return Vector3(1.0f, 0.0f, 0.0f);
	case SWEEP_DIRECTION::NEGATIVE_X:
		return Vector3(-1.0f, 0.0f, 0.0f);
	case SWEEP_DIRECTION::POSITIVE_Z:
		return Vector3(0.0f, 0.0f, 1.0f);
	case SWEEP_DIRECTION::NEGATIVE_Z:
	case SWEEP_DIRECTION::COUNT:
		break;
	}
	return Vector3(0.0f, 0.0f, -1.0f);
}

Vector3 Gimmick::ToSideVector(SWEEP_DIRECTION direction)
{
	// 進む向きを上から見て右へ 90 度回したもの
	const Vector3 forward = ToVector(direction);
	return Vector3(forward.z, 0.0f, -forward.x);
}

const char* Gimmick::GetDirectionName(SWEEP_DIRECTION direction)
{
	const int index = static_cast<int>(direction);
	return index >= 0 && index < static_cast<int>(SWEEP_DIRECTION::COUNT) ? DIRECTION_NAMES[index] : "?";
}

float Gimmick::GetSpawnDistance()
{
	return SPAWN_DISTANCE;
}

MeshRenderer* Gimmick::CreateFittedModel(GameObject* parent, const char* name, const char* modelPath, float size, float& outHeight)
{
	outHeight = 0.0f;
	GameObject* child = parent->GetScene()->CreateGameObject(name);
	child->SetLayer(parent->GetLayer());
	child->GetTransform()->SetParent(parent->GetTransform(), false);
	MeshRenderer* renderer = child->AddComponent<MeshRenderer>(modelPath);
	const Model* model = renderer->GetModel();
	if (model == nullptr)
	{
		return nullptr;
	}
	const Bounds& bounds = model->GetMesh().GetBounds();
	const Vector3 modelSize = bounds.GetSize();
	const float width = Mathf::Max(modelSize.x, modelSize.z);
	const float scale = width > 0.0f ? size / width : 1.0f;
	renderer->SetImportScale(scale);
	// 底を親の原点に合わせ、横は真ん中に寄せる
	const Vector3 center = bounds.GetCenter();
	child->GetTransform()->SetLocalPosition(Vector3(-center.x * scale, -bounds.GetMin().y * scale, -center.z * scale));
	outHeight = modelSize.y * scale;
	return renderer;
}

void Gimmick::UpdateWarning(float progress, float deltaTime)
{
	(void)progress;
	(void)deltaTime;
}

void Gimmick::OnActivate()
{
}

void Gimmick::UpdateActive(float time, float deltaTime)
{
	(void)time;
	(void)deltaTime;
	FinishActive();
}

void Gimmick::UpdateFinish(float progress, float deltaTime)
{
	(void)progress;
	(void)deltaTime;
}

void Gimmick::SetTimes(float warningTime, float finishTime)
{
	warningTime_ = Mathf::Max(warningTime, 0.0f);
	finishTime_ = Mathf::Max(finishTime, 0.0f);
}

void Gimmick::FinishActive()
{
	if (phase_ != GIMMICK_PHASE::ACTIVE)
	{
		return;
	}
	phase_ = GIMMICK_PHASE::FINISH;
	phaseTime_ = 0.0f;
}

bool Gimmick::DamagePlayer(const Vector3& knockback)
{
	if (context_.health == nullptr)
	{
		return false;
	}
	return context_.health->TakeDamage(knockback);
}

Vector3 Gimmick::GetPlayerFoot() const
{
	return context_.player != nullptr ? context_.player->GetPosition() : Vector3(0.0f, -100.0f, 0.0f);
}

float Gimmick::GetPlayerRadius() const
{
	return context_.playerBody != nullptr ? context_.playerBody->GetRadius() : DEFAULT_PLAYER_RADIUS;
}

float Gimmick::GetPlayerHeight() const
{
	return context_.playerBody != nullptr ? context_.playerBody->GetHeight() : DEFAULT_PLAYER_HEIGHT;
}

void Gimmick::ShakeCamera(float trauma)
{
	if (context_.camera != nullptr)
	{
		context_.camera->AddTrauma(trauma);
	}
}
