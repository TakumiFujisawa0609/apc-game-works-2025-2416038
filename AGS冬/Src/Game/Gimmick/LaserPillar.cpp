#include "Game/Gimmick/LaserPillar.h"

#include <cmath>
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

	// 1 往復の間に進む距離の下限（m。0 で割らないように）
	constexpr float MIN_SWAY_LENGTH = 1.0f;

	// 1 往復分の角度（ラジアン）
	constexpr float FULL_CIRCLE = 6.2831853f;

	// マテリアルの値の名前
	constexpr const char* CHARGE = "_Charge";
	constexpr const char* INTENSITY = "_Intensity";
	constexpr const char* SEED = "_Seed";
}

LaserPillar::LaserPillar(const GimmickContext& context, const PillarSettings& settings, SWEEP_DIRECTION direction, float startSide, float endSide)
	: Gimmick(context)
	, settings_(settings)
	, direction_(direction)
{
	SetTimes(settings_.warningTime, FADE_TIME);
	const Vector3 forward = ToVector(direction_);
	const Vector3 side = ToSideVector(direction_);
	// 往復しても床からはみ出さないように、往復の中心を内側へ寄せる
	const float centerLimit = Mathf::Max(FLOOR_HALF_WIDTH - settings_.swayWidth - settings_.radius, 0.0f);
	const float startCenter = Mathf::Clamp(startSide, -centerLimit, centerLimit);
	const float endCenter = Mathf::Clamp(endSide, -centerLimit, centerLimit);
	start_ = forward * -GetSpawnDistance() + side * startCenter;
	end_ = forward * GetSpawnDistance() + side * endCenter;
	// 最初は床の内側へ動く（左右の列から 2 本同時に出すと、左右対称に動く）
	swaySign_ = startCenter > 0.0f ? -1.0f : 1.0f;
	pathLength_ = Mathf::Max((end_ - start_).Magnitude(), 0.01f);
}

const char* LaserPillar::GetTypeName() const
{
	return "LaserPillar";
}

void LaserPillar::Start()
{
	GameObject* owner = GetGameObject();
	GetTransform()->SetPosition(start_);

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
	material_->SetFloat(SEED, start_.x * 0.37f + start_.z * 0.91f);
	ApplyCharge(0.0f, 1.0f);

	loopSound_ = owner->AddComponent<AudioSource>(Resources::LoadAudioClip(GameAudio::LASER_SE_PATH), AUDIO_GROUP::SE);
	loopSound_->SetLoop(true);
	loopSound_->SetPlayOnStart(false);

	// 通り道にあるパネルを点滅させる（同じパネルを何度も点滅させないよう、1 回ずつ）
	if (context_.grid != nullptr)
	{
		std::vector<bool> isWarned(PanelGrid::PANEL_COUNT, false);
		for (int i = 0; i <= PATH_SAMPLES; ++i)
		{
			const int index = context_.grid->FindPanelIndex(GetPathPoint(static_cast<float>(i) / static_cast<float>(PATH_SAMPLES)));
			if (index >= 0 && !isWarned[index])
			{
				isWarned[index] = true;
				context_.grid->GetPanel(index)->ShowWarning(PILLAR_COLOR, settings_.warningTime);
			}
		}
	}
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
}

void LaserPillar::UpdateActive(float time, float deltaTime)
{
	(void)time;
	distance_ += settings_.speed * deltaTime;
	const Vector3 position = GetPathPoint(distance_ / pathLength_);
	GetTransform()->SetPosition(position);

	// 当たり判定：上から見て柱と体が重なっていたら当たり（柱は高いので、跳んでもかわせない）
	const Vector3 foot = GetPlayerFoot();
	Vector3 offset(foot.x - position.x, 0.0f, foot.z - position.z);
	const float hitDistance = settings_.radius + GetPlayerRadius();
	if (offset.SqrMagnitude() < hitDistance * hitDistance && foot.y < settings_.height)
	{
		// 柱から離れる向きへ押し出す（真上にいたら、進む向きの横へ）
		if (offset.SqrMagnitude() < 0.0001f)
		{
			offset = ToSideVector(direction_);
		}
		DamagePlayer(offset.Normalized() * settings_.knockback + Vector3::UP * KNOCKBACK_UP);
	}

	if (distance_ >= pathLength_)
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

Vector3 LaserPillar::GetPathPoint(float t) const
{
	const float rate = Mathf::Clamp01(t);
	const float phase = rate * pathLength_ / Mathf::Max(settings_.swayLength, MIN_SWAY_LENGTH) * FULL_CIRCLE;
	const float sway = std::sin(phase) * settings_.swayWidth * swaySign_;
	return Vector3::Lerp(start_, end_, rate) + ToSideVector(direction_) * sway;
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
