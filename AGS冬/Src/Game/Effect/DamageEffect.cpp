#include "Game/Effect/DamageEffect.h"

#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/ShaderPostEffect.h"
#include "Engine/Rendering/Vignette.h"
#include "Game/Camera/ThirdPersonCamera.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// ダメージのときの画面のふちの色
	const Color DAMAGE_VIGNETTE_COLOR = Color(0.75f, 0.0f, 0.05f);
}

DamageEffect::DamageEffect(ThirdPersonCamera* camera, ShaderPostEffect* chromaticAberration, Vignette* vignette)
	: camera_(camera)
	, chromaticAberration_(chromaticAberration)
	, vignette_(vignette)
{
}

const char* DamageEffect::GetTypeName() const
{
	return "DamageEffect";
}

void DamageEffect::Awake()
{
	LoadParameters();
	if (vignette_ != nullptr)
	{
		baseVignetteIntensity_ = vignette_->GetIntensity();
	}
}

void DamageEffect::Update()
{
	// ヒットストップ中も演出は進める（時間の速さに関係ない経過時間を使う）
	const float deltaTime = Time::GetUnscaledDeltaTime();

	if (isHitStopping_)
	{
		hitStopTimer_ -= deltaTime;
		if (hitStopTimer_ <= 0.0f)
		{
			isHitStopping_ = false;
			// その間にポーズなどで速さが変えられていたら、そちらを優先する
			if (Time::GetTimeScale() == HIT_STOP_TIME_SCALE)
			{
				Time::SetTimeScale(1.0f);
			}
		}
	}

	effect_ = Mathf::Max(0.0f, effect_ - deltaTime / Mathf::Max(fadeTime_, 0.01f));
	const float amount = effect_ * effect_;
	if (chromaticAberration_ != nullptr)
	{
		chromaticAberration_->SetEnabled(amount > 0.0f);
		chromaticAberration_->GetMaterial().SetFloat(STRENGTH, aberrationStrength_ * amount);
	}
	if (vignette_ != nullptr)
	{
		vignette_->SetIntensity(Mathf::Lerp(baseVignetteIntensity_, vignetteIntensity_, amount));
		vignette_->SetColor(Color::Lerp(Color::BLACK, DAMAGE_VIGNETTE_COLOR, amount));
	}
}

void DamageEffect::OnDestroy()
{
	// ヒットストップ中にシーンを抜けても、次のシーンが遅いままにならないように
	if (isHitStopping_ && Time::GetTimeScale() == HIT_STOP_TIME_SCALE)
	{
		Time::SetTimeScale(1.0f);
	}
}

void DamageEffect::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("ヒットストップ(秒)", &hitStopTime_, 0.0f, 0.3f);
	ImGui::SliderFloat("カメラの揺れ", &trauma_, 0.0f, 1.0f);
	ImGui::SliderFloat("色収差", &aberrationStrength_, 0.0f, 0.06f);
	ImGui::SliderFloat("赤いふち", &vignetteIntensity_, 0.0f, 1.0f);
	ImGui::SliderFloat("戻る時間(秒)", &fadeTime_, 0.05f, 2.0f);
	if (ImGui::Button("鳴らす"))
	{
		Play();
	}
#endif
}

bool DamageEffect::HasParameters() const
{
	return true;
}

void DamageEffect::ToJson(nlohmann::json& json) const
{
	json["hitStopTime"] = hitStopTime_;
	json["trauma"] = trauma_;
	json["aberrationStrength"] = aberrationStrength_;
	json["vignetteIntensity"] = vignetteIntensity_;
	json["fadeTime"] = fadeTime_;
}

void DamageEffect::FromJson(const nlohmann::json& json)
{
	hitStopTime_ = json.value("hitStopTime", hitStopTime_);
	trauma_ = json.value("trauma", trauma_);
	aberrationStrength_ = json.value("aberrationStrength", aberrationStrength_);
	vignetteIntensity_ = json.value("vignetteIntensity", vignetteIntensity_);
	fadeTime_ = json.value("fadeTime", fadeTime_);
}

void DamageEffect::Play(float strength)
{
	effect_ = Mathf::Clamp01(strength);
	if (camera_ != nullptr)
	{
		camera_->AddTrauma(trauma_ * strength);
	}
	// 止まっていない（ポーズ中でない）ときだけヒットストップする
	if (hitStopTime_ > 0.0f && Time::GetTimeScale() == 1.0f)
	{
		Time::SetTimeScale(HIT_STOP_TIME_SCALE);
		hitStopTimer_ = hitStopTime_;
		isHitStopping_ = true;
	}
}
