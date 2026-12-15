#include "Game/Stage/StudioLights.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Light.h"
#include "Game/Stage/PanelGrid.h"
#include "Game/Stage/TvScreen.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

StudioLights::StudioLights(Light* light, Camera* camera, PanelGrid* grid, TvScreen* tv)
	: light_(light)
	, camera_(camera)
	, grid_(grid)
	, tv_(tv)
	, random_(std::random_device{}())
{
}

const char* StudioLights::GetTypeName() const
{
	return "StudioLights";
}

void StudioLights::Start()
{
	if (light_ != nullptr)
	{
		lightColor_ = light_->GetColor();
		ambientColor_ = light_->GetAmbientColor();
	}
	if (camera_ != nullptr)
	{
		backgroundColor_ = camera_->GetBackgroundColor();
	}
}

void StudioLights::Update()
{
	if (state_ == BLACKOUT_STATE::NORMAL)
	{
		return;
	}
	const float deltaTime = Time::GetDeltaTime();
	stateTimer_ += deltaTime;

	// ちらつき：暗い / 明るいを、ばらばらな長さで切り替える
	flickerTimer_ -= deltaTime;
	if (flickerTimer_ <= 0.0f)
	{
		std::uniform_real_distribution<float> length(FLICKER_MIN, FLICKER_MAX);
		flickerTimer_ = length(random_);
		isFlickerDark_ = !isFlickerDark_;
	}

	switch (state_)
	{
	case BLACKOUT_STATE::FLICKER_OUT:
		Apply(isFlickerDark_ ? 1.0f : 0.0f);
		if (stateTimer_ >= FLICKER_OUT_TIME)
		{
			state_ = BLACKOUT_STATE::DARK;
			stateTimer_ = 0.0f;
		}
		break;
	case BLACKOUT_STATE::DARK:
		Apply(1.0f);
		if (stateTimer_ >= darkTime_)
		{
			state_ = BLACKOUT_STATE::FLICKER_IN;
			stateTimer_ = 0.0f;
		}
		break;
	case BLACKOUT_STATE::FLICKER_IN:
		Apply(isFlickerDark_ ? 1.0f : 0.0f);
		if (stateTimer_ >= FLICKER_IN_TIME)
		{
			Restore();
		}
		break;
	case BLACKOUT_STATE::NORMAL:
		break;
	}
}

void StudioLights::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	const char* stateNames[] = { "ふつう", "消える前", "停電中", "戻る前" };
	ImGui::Text("状態: %s", stateNames[static_cast<int>(state_)]);
	ImGui::SliderFloat("ライト", &lightLevel_, 0.0f, 1.0f);
	ImGui::SliderFloat("環境光", &ambientLevel_, 0.0f, 1.0f);
	ImGui::SliderFloat("背景", &backgroundLevel_, 0.0f, 1.0f);
	ImGui::SliderFloat("パネル", &panelLevel_, 0.0f, 1.0f);
	ImGui::SliderFloat("テレビ", &tvLevel_, 0.0f, 1.0f);
	ImGui::SliderFloat("試す長さ(秒)", &testDuration_, 1.0f, 30.0f);
	if (ImGui::Button("停電させる"))
	{
		StartBlackout(testDuration_);
	}
	ImGui::SameLine();
	if (ImGui::Button("戻す"))
	{
		Restore();
	}
#endif
}

void StudioLights::StartBlackout(float duration)
{
	state_ = BLACKOUT_STATE::FLICKER_OUT;
	stateTimer_ = 0.0f;
	darkTime_ = Mathf::Max(duration, 0.0f);
	flickerTimer_ = 0.0f;
	isFlickerDark_ = false;
}

void StudioLights::Restore()
{
	state_ = BLACKOUT_STATE::NORMAL;
	stateTimer_ = 0.0f;
	Apply(0.0f);
}

bool StudioLights::IsBlackout() const
{
	return state_ != BLACKOUT_STATE::NORMAL;
}

void StudioLights::Apply(float darkness)
{
	const float t = Mathf::Clamp01(darkness);
	if (light_ != nullptr)
	{
		light_->SetColor(lightColor_ * Mathf::Lerp(1.0f, lightLevel_, t));
		light_->SetAmbientColor(ambientColor_ * Mathf::Lerp(1.0f, ambientLevel_, t));
	}
	if (camera_ != nullptr)
	{
		camera_->SetBackgroundColor(backgroundColor_ * Mathf::Lerp(1.0f, backgroundLevel_, t));
	}
	if (grid_ != nullptr)
	{
		grid_->SetBrightnessScale(Mathf::Lerp(1.0f, panelLevel_, t));
	}
	if (tv_ != nullptr)
	{
		tv_->SetBrightnessScale(Mathf::Lerp(1.0f, tvLevel_, t));
	}
}
