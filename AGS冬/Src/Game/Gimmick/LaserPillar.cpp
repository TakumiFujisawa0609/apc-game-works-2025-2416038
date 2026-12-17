#include "Game/Gimmick/LaserPillar.h"

#include <algorithm>
#include <vector>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Rendering/RenderState.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Gimmick/SweepLaser.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

namespace
{
	// 色（横レーザーと見分けられるよう橙にする）
	const Color PILLAR_COLOR = Color(1.0f, 0.5f, 0.05f);

	// 明るさ
	constexpr float PILLAR_INTENSITY = 2.4f;

	// 床の中心から端までの長さ（m。パネル 3 枚の半分）
	constexpr float FLOOR_HALF_WIDTH = PanelGrid::SPACING * 1.5f;

	// マテリアルの値の名前
	constexpr const char* CHARGE = "_Charge";
	constexpr const char* INTENSITY = "_Intensity";
	constexpr const char* SEED = "_Seed";
}

LaserPillar::LaserPillar(const GimmickContext& context, const PillarSettings& settings, SWEEP_DIRECTION direction, PILLAR_SIDE enterSide)
	: Gimmick(context)
	, settings_(settings)
	, direction_(direction)
{
	SetTimes(settings_.warningTime, FADE_TIME);
	BuildPath(enterSide);
}

const char* LaserPillar::GetTypeName() const
{
	return "LaserPillar";
}

void LaserPillar::Start()
{
	GameObject* owner = GetGameObject();
	GetTransform()->SetPosition(position_);

	// 柱：カプセル（高さ 2・直径 1）を細長く伸ばす。底が床に少し埋まるように下げる
	GameObject* pillar = owner->GetScene()->CreateGameObject("Pillar");
	pillar->SetLayer(owner->GetLayer());
	pillar->GetTransform()->SetParent(GetTransform(), false);
	pillar->GetTransform()->SetLocalPosition(Vector3::UP * (settings_.height * 0.5f - settings_.radius));
	pillar->GetTransform()->SetLocalScale(Vector3(settings_.radius * 2.0f, settings_.height * 0.5f, settings_.radius * 2.0f));
	PrimitiveRenderer* renderer = pillar->AddComponent<PrimitiveRenderer>(PRIMITIVE_TYPE::CAPSULE);
	material_ = &renderer->GetMaterial();
	material_->SetShader(Shader::Find(SweepLaser::BEAM_SHADER_NAME));
	material_->SetTransparent(true);
	material_->SetBlendMode(BLEND_MODE::ADDITIVE);
	material_->SetZWrite(false);
	material_->SetColor(Material::BASE_COLOR, PILLAR_COLOR);
	material_->SetFloat(SEED, position_.x * 0.37f + position_.z * 0.91f);
	ApplyCharge(0.0f, 1.0f);

	loopSound_ = owner->AddComponent<AudioSource>(Resources::LoadAudioClip(GameAudio::LASER_SE_PATH), AUDIO_GROUP::SE);
	loopSound_->SetLoop(true);
	loopSound_->SetPlayOnStart(false);

	// 最初に横切る列だけを点滅させる（全部のパネルを一度に点滅させると、どこから来るか分からない）
	ShowSweepWarning(0, settings_.warningTime, true);
}

void LaserPillar::OnDestroy()
{
	if (loopSound_ != nullptr)
	{
		loopSound_->Stop();
	}
}

void LaserPillar::UpdateWarning(float progress, float deltaTime)
{
	(void)deltaTime;
	ApplyCharge(Mathf::Clamp01((progress - 0.8f) / 0.2f) * 0.5f, 1.0f);
}

void LaserPillar::OnActivate()
{
	ApplyCharge(1.0f, 1.0f);
	if (loopSound_ != nullptr)
	{
		loopSound_->Play();
	}
	WarnNextSweep();
}

void LaserPillar::UpdateActive(float time, float deltaTime)
{
	(void)time;
	MoveAlongPath(settings_.speed * deltaTime);
	GetTransform()->SetPosition(position_);

	// 当たり判定：上から見て柱と体が重なっていたら当たり（柱は高いので、跳んでもかわせない）
	const Vector3 foot = GetPlayerFoot();
	Vector3 offset(foot.x - position_.x, 0.0f, foot.z - position_.z);
	const float hitDistance = settings_.radius + GetPlayerRadius();
	if (offset.SqrMagnitude() < hitDistance * hitDistance && foot.y < settings_.height)
	{
		// 柱から離れる向きへ押し出す（真上にいたら、柱が通り終わった手前の列へ）
		if (offset.SqrMagnitude() < 0.0001f)
		{
			offset = ToVector(direction_) * -1.0f;
		}
		DamagePlayer(offset.Normalized() * settings_.knockback + Vector3::UP * KNOCKBACK_UP);
	}

	if (IsPathFinished())
	{
		if (loopSound_ != nullptr)
		{
			loopSound_->Stop();
		}
		FinishActive();
	}
}

void LaserPillar::UpdateFinish(float progress, float deltaTime)
{
	(void)deltaTime;
	ApplyCharge(1.0f, 1.0f - progress);
}

void LaserPillar::BuildPath(PILLAR_SIDE enterSide)
{
	const Vector3 forward = ToVector(direction_);
	const Vector3 side = ToSideVector(direction_);
	const int sweepCount = std::max(settings_.sweepCount, 1);
	const float sweepSpacing = FLOOR_HALF_WIDTH * 2.0f / static_cast<float>(sweepCount);
	float sideSign = enterSide == PILLAR_SIDE::LEFT ? -1.0f : 1.0f;

	path_.clear();
	for (int i = 0; i < sweepCount; ++i)
	{
		// 曲がるのは床の端。最初に入る所と最後に抜ける所だけ、床の外まで伸ばす
		const Vector3 rowCenter = forward * (-FLOOR_HALF_WIDTH + sweepSpacing * (static_cast<float>(i) + 0.5f));
		const float startDistance = i == 0 ? GetSpawnDistance() : FLOOR_HALF_WIDTH;
		const float endDistance = i == sweepCount - 1 ? GetSpawnDistance() : FLOOR_HALF_WIDTH;
		path_.push_back(rowCenter + side * (startDistance * sideSign));
		path_.push_back(rowCenter - side * (endDistance * sideSign));
		sideSign = -sideSign;
	}
	segmentIndex_ = 0;
	position_ = path_.front();
}

void LaserPillar::MoveAlongPath(float distance)
{
	// 1 フレームの間に曲がり角を越えたら、余った分を次の線で進む
	while (distance > 0.0f && !IsPathFinished())
	{
		const Vector3 target = path_[segmentIndex_ + 1];
		const Vector3 toTarget = target - position_;
		const float remaining = toTarget.Magnitude();
		if (distance < remaining)
		{
			position_ += toTarget * (distance / remaining);
			return;
		}
		distance -= remaining;
		position_ = target;
		++segmentIndex_;
		// 次の列を横切り始めたら、その次の列を予告する
		if (!IsPathFinished() && segmentIndex_ % 2 == 0)
		{
			WarnNextSweep();
		}
	}
}

bool LaserPillar::IsPathFinished() const
{
	return segmentIndex_ + 1 >= static_cast<int>(path_.size());
}

void LaserPillar::WarnNextSweep()
{
	if (segmentIndex_ + 2 >= static_cast<int>(path_.size()))
	{
		return;
	}
	// 今の列を横切って、前へ進み終わるまで（＝次の列に着くまで）点滅させる
	const float distance = (path_[segmentIndex_ + 1] - path_[segmentIndex_]).Magnitude() + (path_[segmentIndex_ + 2] - path_[segmentIndex_ + 1]).Magnitude();
	ShowSweepWarning(segmentIndex_ / 2 + 1, distance / Mathf::Max(settings_.speed, 0.01f), false);
}

void LaserPillar::ShowSweepWarning(int sweepIndex, float duration, bool isOverwriting)
{
	const int startIndex = sweepIndex * 2;
	if (context_.grid == nullptr || startIndex + 1 >= static_cast<int>(path_.size()))
	{
		return;
	}
	// 同じパネルを何度も点滅させないよう、1 回ずつ
	std::vector<bool> isWarned(PanelGrid::PANEL_COUNT, false);
	for (int i = 0; i <= SWEEP_SAMPLES; ++i)
	{
		const float rate = static_cast<float>(i) / static_cast<float>(SWEEP_SAMPLES);
		const int index = context_.grid->FindPanelIndex(Vector3::Lerp(path_[startIndex], path_[startIndex + 1], rate));
		if (index < 0 || isWarned[index])
		{
			continue;
		}
		isWarned[index] = true;
		Panel* panel = context_.grid->GetPanel(index);
		if (isOverwriting || !panel->IsWarning())
		{
			panel->ShowWarning(PILLAR_COLOR, duration);
		}
	}
}

void LaserPillar::ApplyCharge(float charge, float intensityScale)
{
	if (material_ == nullptr)
	{
		return;
	}
	material_->SetFloat(CHARGE, charge);
	material_->SetFloat(INTENSITY, PILLAR_INTENSITY * intensityScale);
}
