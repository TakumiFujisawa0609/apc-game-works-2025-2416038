#include "Game/Gimmick/SweepLaser.h"

#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Rendering/RenderState.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

namespace
{
	// 色（低い：赤、高い：紫。高さの違いを色でも見分けられるように）
	const Color LOW_COLOR = Color(1.0f, 0.12f, 0.08f);
	const Color HIGH_COLOR = Color(0.85f, 0.2f, 1.0f);

	// ビームの明るさ（Bloom でにじむ明るさ）
	constexpr float BEAM_INTENSITY = 2.6f;

	// マテリアルの値の名前
	constexpr const char* CHARGE = "_Charge";
	constexpr const char* INTENSITY = "_Intensity";
	constexpr const char* SEED = "_Seed";
}

SweepLaser::SweepLaser(const GimmickContext& context, const LaserSettings& settings, SWEEP_DIRECTION direction, LASER_HEIGHT height)
	: Gimmick(context)
	, settings_(settings)
	, direction_(direction)
	, heightType_(height)
{
	SetTimes(settings_.warningTime, FADE_TIME);
	height_ = heightType_ == LASER_HEIGHT::LOW ? settings_.lowHeight : settings_.highHeight;
	forward_ = ToVector(direction_);
}

const char* SweepLaser::GetTypeName() const
{
	return "SweepLaser";
}

void SweepLaser::Start()
{
	GameObject* owner = GetGameObject();
	Scene* scene = owner->GetScene();
	const Vector3 side = ToSideVector(direction_);
	const Color color = heightType_ == LASER_HEIGHT::LOW ? LOW_COLOR : HIGH_COLOR;

	travel_ = -GetSpawnDistance();
	GetTransform()->SetPosition(forward_ * travel_ + Vector3::UP * height_);

	// ビーム：横向きの細長い箱（進む向きと直角に、床の幅いっぱい）
	GameObject* beam = scene->CreateGameObject("Beam");
	beam->SetLayer(owner->GetLayer());
	beam->GetTransform()->SetParent(GetTransform(), false);
	const bool isAlongX = Mathf::Abs(side.x) > 0.5f;
	beam->GetTransform()->SetLocalScale(isAlongX
		? Vector3(BEAM_LENGTH, settings_.thickness, settings_.thickness)
		: Vector3(settings_.thickness, settings_.thickness, BEAM_LENGTH));
	PrimitiveRenderer* beamRenderer = beam->AddComponent<PrimitiveRenderer>(PRIMITIVE_TYPE::CUBE);
	beamMaterial_ = &beamRenderer->GetMaterial();
	beamMaterial_->SetShader(Shader::Find(BEAM_SHADER_NAME));
	beamMaterial_->SetTransparent(true);
	beamMaterial_->SetBlendMode(BLEND_MODE::ADDITIVE);
	beamMaterial_->SetZWrite(false);
	beamMaterial_->SetColor(Material::BASE_COLOR, color);
	beamMaterial_->SetFloat(SEED, static_cast<float>(direction_) * 1.7f + height_);
	ApplyCharge(0.0f, 1.0f);

	// 両端の発射口（旧版のレーザーの赤い球）
	for (int i = 0; i < 2; ++i)
	{
		GameObject* emitter = scene->CreateGameObject("Emitter");
		emitter->SetLayer(owner->GetLayer());
		emitter->GetTransform()->SetParent(GetTransform(), false);
		const float sign = i == 0 ? -1.0f : 1.0f;
		emitter->GetTransform()->SetLocalPosition(side * (BEAM_LENGTH * 0.5f * sign) - Vector3::UP * (EMITTER_SIZE * 0.5f));
		float emitterHeight = 0.0f;
		if (MeshRenderer* renderer = CreateFittedModel(emitter, "Emitter Model", EMITTER_MODEL_PATH, EMITTER_SIZE, emitterHeight))
		{
			renderer->SetShader("Unlit");
			renderer->SetColor(color);
		}
	}

	// 発射中に鳴らし続ける音
	loopSound_ = owner->AddComponent<AudioSource>(Resources::LoadAudioClip(GameAudio::LASER_SE_PATH), AUDIO_GROUP::SE);
	loopSound_->SetLoop(true);
	loopSound_->SetPlayOnStart(false);

	// 出てくる側の列のパネルを点滅させる
	if (context_.grid != nullptr)
	{
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			const Vector3 top = context_.grid->GetPanelTop(i);
			const float along = top.x * forward_.x + top.z * forward_.z;
			// 出てくる側の端の列（進む向きに測って、いちばん手前の列）
			if (along < -PanelGrid::SPACING * 0.5f)
			{
				context_.grid->GetPanel(i)->ShowWarning(color, settings_.warningTime);
			}
		}
	}
}

void SweepLaser::OnDestroy()
{
	if (loopSound_ != nullptr)
	{
		loopSound_->Stop();
	}
}

void SweepLaser::UpdateWarning(float progress, float deltaTime)
{
	(void)deltaTime;
	// 予告の最後の 2 割で、だんだん明るくして「もう撃つ」を見せる
	ApplyCharge(Mathf::Clamp01((progress - 0.8f) / 0.2f) * 0.5f, 1.0f);
}

void SweepLaser::OnActivate()
{
	ApplyCharge(1.0f, 1.0f);
	if (loopSound_ != nullptr)
	{
		loopSound_->Play();
	}
}

void SweepLaser::UpdateActive(float time, float deltaTime)
{
	(void)time;
	travel_ += settings_.speed * deltaTime;
	GetTransform()->SetPosition(forward_ * travel_ + Vector3::UP * height_);

	// 当たり判定：進む向きの位置が重なっていて、高さも重なっていたら当たり
	const Vector3 foot = GetPlayerFoot();
	const float playerAlong = foot.x * forward_.x + foot.z * forward_.z;
	const float halfThickness = settings_.thickness * 0.5f;
	const bool isAlongHit = Mathf::Abs(playerAlong - travel_) < GetPlayerRadius() + halfThickness;
	const bool isHeightHit = foot.y < height_ + halfThickness && foot.y + GetPlayerHeight() > height_ - halfThickness;
	if (isAlongHit && isHeightHit)
	{
		const float up = heightType_ == LASER_HEIGHT::LOW ? KNOCKBACK_UP : 0.0f;
		DamagePlayer(forward_ * settings_.knockback + Vector3::UP * up);
	}

	if (travel_ >= GetSpawnDistance())
	{
		if (loopSound_ != nullptr)
		{
			loopSound_->Stop();
		}
		FinishActive();
	}
}

void SweepLaser::UpdateFinish(float progress, float deltaTime)
{
	(void)deltaTime;
	ApplyCharge(1.0f, 1.0f - progress);
}

void SweepLaser::ApplyCharge(float charge, float intensityScale)
{
	if (beamMaterial_ == nullptr)
	{
		return;
	}
	beamMaterial_->SetFloat(CHARGE, charge);
	beamMaterial_->SetFloat(INTENSITY, BEAM_INTENSITY * intensityScale);
}
