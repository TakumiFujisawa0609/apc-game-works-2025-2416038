#include "Game/Gimmick/RollingBall.h"

#include <cmath>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/BlobShadow.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

namespace
{
	// 影の大きさ（半径に対する割合）
	constexpr float SHADOW_SCALE = 0.75f;
}

RollingBall::RollingBall(const GimmickContext& context, const BallSettings& settings, SWEEP_DIRECTION direction, float laneSide)
	: Gimmick(context)
	, settings_(settings)
	, direction_(direction)
	, laneSide_(laneSide)
{
	SetTimes(settings_.warningTime, 1.0f);
	radius_ = settings_.diameter * 0.5f;
	forward_ = ToVector(direction_);
	side_ = ToSideVector(direction_);
	// 床の外、端のすぐ手前から出てくる
	startTravel_ = -(GetSpawnDistance() + radius_ * 0.2f);
	travel_ = startTravel_;
}

const char* RollingBall::GetTypeName() const
{
	return "RollingBall";
}

void RollingBall::Start()
{
	GameObject* owner = GetGameObject();
	Scene* scene = owner->GetScene();

	// 中心（回す点）→ モデルを置く点（中心から半径だけ下）→ モデル、の順に親子にする
	GameObject* pivot = scene->CreateGameObject("Ball Pivot");
	pivot->SetLayer(owner->GetLayer());
	pivot_ = pivot->GetTransform();
	pivot_->SetParent(GetTransform(), false);
	pivot_->SetLocalPosition(Vector3::UP * radius_);

	GameObject* holder = scene->CreateGameObject("Ball Holder");
	holder->SetLayer(owner->GetLayer());
	holder->GetTransform()->SetParent(pivot_, false);
	holder->GetTransform()->SetLocalPosition(Vector3::UP * -radius_);
	float height = 0.0f;
	MeshRenderer* model = CreateFittedModel(holder, "Ball Model", MODEL_PATH, settings_.diameter, height);
	if (model != nullptr)
	{
		// モデルは白いので、鉄らしい暗い色にする
		for (int i = 0; i < model->GetMaterialCount(); ++i)
		{
			model->GetMaterial(i).SetColor(Material::BASE_COLOR, Color(BALL_RED, BALL_GREEN, BALL_BLUE));
		}
	}

	owner->AddComponent<BlobShadow>(radius_ * SHADOW_SCALE);

	// 通る列のパネルを、転がり終わるまで点滅させる
	if (context_.grid != nullptr)
	{
		const float rollDistance = (GetSpawnDistance() + radius_) - startTravel_;
		const float warningDuration = settings_.warningTime + rollDistance / Mathf::Max(settings_.speed, 0.1f);
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			const Vector3 top = context_.grid->GetPanelTop(i);
			const float lateral = top.x * side_.x + top.z * side_.z;
			if (Mathf::Abs(lateral - laneSide_) < PanelGrid::SPACING * 0.5f)
			{
				context_.grid->GetPanel(i)->ShowWarning(Color(WARNING_RED, WARNING_GREEN, WARNING_BLUE), warningDuration);
			}
		}
	}
	PlaceAt(travel_);
}

void RollingBall::UpdateWarning(float progress, float deltaTime)
{
	(void)deltaTime;
	// 端で前後に小さく揺れる（だんだん大きく）
	const float wobble = std::sin(progress * 30.0f) * WOBBLE_DISTANCE * progress;
	PlaceAt(startTravel_ + wobble);
}

void RollingBall::OnActivate()
{
	ShakeCamera(settings_.shake);
	if (context_.sound != nullptr)
	{
		context_.sound->PlayOneShot(Resources::LoadAudioClip(GameAudio::WEIGHT_LAND_SE_PATH));
	}
}

void RollingBall::UpdateActive(float time, float deltaTime)
{
	(void)time;
	travel_ += settings_.speed * deltaTime;
	PlaceAt(travel_);

	// 当たり判定：鉄球の中心と、プレイヤーの体（縦の線）の近さ
	const Vector3 center = pivot_->GetPosition();
	const Vector3 foot = GetPlayerFoot();
	const float playerRadius = GetPlayerRadius();
	const float bodyBottom = foot.y + playerRadius;
	const float bodyTop = foot.y + GetPlayerHeight() - playerRadius;
	const Vector3 closest(foot.x, Mathf::Clamp(center.y, bodyBottom, Mathf::Max(bodyBottom, bodyTop)), foot.z);
	const float hitDistance = radius_ + playerRadius;
	if ((closest - center).SqrMagnitude() < hitDistance * hitDistance)
	{
		// 列の外側へはじく（真ん中にいたら、床の中心の側へ）
		float lateral = (foot.x * side_.x + foot.z * side_.z) - laneSide_;
		if (Mathf::Abs(lateral) < 0.1f)
		{
			lateral = laneSide_ > 0.0f ? -1.0f : 1.0f;
		}
		const Vector3 away = side_ * (lateral > 0.0f ? 1.0f : -1.0f);
		DamagePlayer(away * settings_.knockback + forward_ * KNOCKBACK_FORWARD + Vector3::UP * KNOCKBACK_UP);
	}

	if (travel_ >= GetSpawnDistance() + radius_)
	{
		FinishActive();
	}
}

void RollingBall::UpdateFinish(float progress, float deltaTime)
{
	(void)progress;
	// 床の外へ出たら、転がりながら落ちていく
	travel_ += settings_.speed * deltaTime;
	PlaceAt(travel_);
	const Vector3 position = GetTransform()->GetPosition();
	GetTransform()->SetPosition(position - Vector3::UP * (FALL_SPEED * progress));
}

void RollingBall::PlaceAt(float travel)
{
	GetTransform()->SetPosition(forward_ * travel + side_ * laneSide_);
	// 転がった距離 ÷ 半径 = 回った角度（ラジアン）
	const float angle = (travel - startTravel_) / radius_ * Mathf::RAD2DEG;
	pivot_->SetLocalRotation(Quaternion::AngleAxis(angle, side_));
}
