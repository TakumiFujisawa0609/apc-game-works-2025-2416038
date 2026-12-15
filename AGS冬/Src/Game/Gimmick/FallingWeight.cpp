#include "Game/Gimmick/FallingWeight.h"

#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/BoxCollider.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/BlobShadow.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

FallingWeight::FallingWeight(const GimmickContext& context, const WeightSettings& settings, int panelIndex)
	: Gimmick(context)
	, settings_(settings)
	, panelIndex_(panelIndex)
{
	SetTimes(settings_.warningTime, settings_.sinkTime);
}

const char* FallingWeight::GetTypeName() const
{
	return "FallingWeight";
}

bool FallingWeight::UsesPanel(int panelIndex) const
{
	// 沈み始めるまでは、そのパネルは危ない（落ちてくる・置かれている）
	return panelIndex == panelIndex_ && GetPhase() != GIMMICK_PHASE::FINISH;
}

void FallingWeight::Start()
{
	GameObject* owner = GetGameObject();
	if (context_.grid != nullptr)
	{
		panel_ = context_.grid->GetPanel(panelIndex_);
		landPosition_ = context_.grid->GetPanelTop(panelIndex_);
	}
	GetTransform()->SetPosition(landPosition_ + Vector3::UP * settings_.fallHeight);

	CreateFittedModel(owner, "Weight Model", MODEL_PATH, settings_.size, height_);

	// 影は空中にいる間だけ（着地したら重り自体が見えるので要らない）
	shadow_ = owner->AddComponent<BlobShadow>(settings_.size * SHADOW_SCALE);

	// 置かれている間だけ通れなくする（落ちている間に当たり判定があると、影のレイが自分に当たる）
	collider_ = owner->AddComponent<BoxCollider>(Vector3(settings_.size, height_, settings_.size));
	collider_->SetCenter(Vector3(0.0f, height_ * 0.5f, 0.0f));
	collider_->SetEnabled(false);

	if (panel_ != nullptr)
	{
		panel_->ShowWarning(Color(WARNING_RED, WARNING_GREEN, WARNING_BLUE), settings_.warningTime + settings_.fallTime);
	}
}

void FallingWeight::UpdateWarning(float progress, float deltaTime)
{
	(void)progress;
	(void)deltaTime;
}

void FallingWeight::OnActivate()
{
}

void FallingWeight::UpdateActive(float time, float deltaTime)
{
	(void)deltaTime;
	if (!hasLanded_)
	{
		// 重力のように、だんだん速く落ちる
		const float t = Mathf::Clamp01(time / Mathf::Max(settings_.fallTime, 0.001f));
		GetTransform()->SetPosition(landPosition_ + Vector3::UP * (settings_.fallHeight * (1.0f - t * t)));
		if (t >= 1.0f)
		{
			Land();
		}
		return;
	}
	if (time >= settings_.fallTime + settings_.stayTime)
	{
		// 沈み始めたら通れるようにする
		collider_->SetEnabled(false);
		FinishActive();
	}
}

void FallingWeight::UpdateFinish(float progress, float deltaTime)
{
	(void)deltaTime;
	// パネルの中へ沈んでいく（パネルは不透明なので、沈んだ分は見えなくなる）
	const float sink = progress * progress * (height_ + 0.2f);
	GetTransform()->SetPosition(landPosition_ - Vector3::UP * sink);
}

void FallingWeight::Land()
{
	hasLanded_ = true;
	GetTransform()->SetPosition(landPosition_);
	shadow_->SetEnabled(false);
	collider_->SetEnabled(true);

	ShakeCamera(settings_.shake);
	if (panel_ != nullptr)
	{
		panel_->ClearWarning();
		panel_->Impact(1.0f);
	}
	if (context_.sound != nullptr)
	{
		context_.sound->PlayOneShot(Resources::LoadAudioClip(GameAudio::WEIGHT_LAND_SE_PATH));
	}

	// 重りの真下（横幅の範囲）で、重りの高さより低いところにいたら当たり
	const Vector3 foot = GetPlayerFoot();
	const Vector3 offset = foot - landPosition_;
	const float halfSize = settings_.size * 0.5f + GetPlayerRadius();
	const bool isInside = Mathf::Abs(offset.x) < halfSize && Mathf::Abs(offset.z) < halfSize;
	if (isInside && foot.y < landPosition_.y + height_)
	{
		// 重りの中心から外へ飛ばす（真ん中にいたら、床の中心へ向かって飛ばす）
		Vector3 away(offset.x, 0.0f, offset.z);
		if (away.SqrMagnitude() < 0.01f)
		{
			away = Vector3(-landPosition_.x, 0.0f, -landPosition_.z);
		}
		if (away.SqrMagnitude() < 0.01f)
		{
			away = Vector3(0.0f, 0.0f, -1.0f);
		}
		DamagePlayer(away.Normalized() * settings_.knockback + Vector3::UP * KNOCKBACK_UP);
	}
}
