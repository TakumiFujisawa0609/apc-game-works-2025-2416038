#include "Game/Stage/TvScreen.h"

#include <cmath>
#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/MeshRenderer.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// 画面の下のふちの中心（モデルの座標。cm）。画面のマテリアルの範囲から求めた値
	const Vector3 MODEL_SCREEN_BOTTOM = Vector3(-125.5f, 175.0f, -262.0f);
}

TvScreen* TvScreen::Create(Scene& scene, int layer, const Vector3& screenBottom, float scale, float tilt)
{
	GameObject* tv = scene.CreateGameObject("TV");
	tv->SetLayer(layer);
	Transform* transform = tv->GetTransform();
	const Quaternion rotation = Quaternion::Euler(tilt, 0.0f, 0.0f);
	transform->SetRotation(rotation);
	// 画面の下のふちが決めた位置にくるように、モデルの原点をずらす
	transform->SetPosition(screenBottom - rotation * (MODEL_SCREEN_BOTTOM * scale));

	MeshRenderer* renderer = tv->AddComponent<MeshRenderer>(MODEL_PATH);
	renderer->SetImportScale(scale);

	Material* screen = nullptr;
	int idleTexture = -1;
	if (const Model* model = renderer->GetModel())
	{
		for (int i = 0; i < model->GetMaterialCount(); ++i)
		{
			if (model->GetMaterialName(i) == SCREEN_MATERIAL_NAME)
			{
				screen = &renderer->GetMaterial(i);
				idleTexture = model->GetMaterialTexture(i);
				break;
			}
		}
	}
	if (screen == nullptr)
	{
		Debug::LogWarning(std::string("テレビの画面のマテリアルが見つかりません: ") + SCREEN_MATERIAL_NAME);
	}
	else
	{
		screen->SetShader(Shader::Find(SHADER_NAME));
	}
	TvScreen* tvScreen = tv->AddComponent<TvScreen>(screen, idleTexture);
	// ローカル座標で覚える（あとで Transform が動いても、画面の中心が付いてくるように）
	tvScreen->screenCenterLocal_ = transform->InverseTransformPoint(screenBottom + rotation * (Vector3::UP * SCREEN_CENTER_HEIGHT));
	return tvScreen;
}

TvScreen::TvScreen(Material* screen, int idleTexture)
	: screen_(screen)
	, idleTexture_(idleTexture)
{
	// 最初は砂嵐をはさまず、ロゴを映しておく
	if (screen_ != nullptr && idleTexture_ != -1)
	{
		screen_->SetTexture(Material::MAIN_TEXTURE, idleTexture_);
	}
}

const char* TvScreen::GetTypeName() const
{
	return "TvScreen";
}

void TvScreen::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	if (switchTimer_ > 0.0f)
	{
		switchTimer_ = Mathf::Max(0.0f, switchTimer_ - deltaTime);
		// 砂嵐がいちばん強い真ん中で、画像を替える（替わる瞬間が見えないように）
		if (switchTimer_ <= SWITCH_TIME * 0.5f && pendingTexture_ != -1)
		{
			if (screen_ != nullptr)
			{
				screen_->SetTexture(Material::MAIN_TEXTURE, pendingTexture_);
			}
			pendingTexture_ = -1;
		}
	}
	power_ = Mathf::MoveTowards(power_, powerTarget_, deltaTime / POWER_TIME);
	ApplyMaterial();
}

void TvScreen::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("明るさ", &brightness_, 0.2f, 3.0f);
	ImGui::SliderFloat("ふくらみ", &curvature_, 0.0f, 0.3f);
	ImGui::SliderFloat("走査線", &scanlineStrength_, 0.0f, 1.0f);
	ImGui::SliderFloat("RGB の縦じま", &maskStrength_, 0.0f, 1.0f);
	ImGui::SliderFloat("砂嵐", &baseStatic_, 0.0f, 1.0f);
	if (ImGui::Button("チャンネルを替える"))
	{
		ShowIdle();
	}
	ImGui::SameLine();
	if (ImGui::Button(powerTarget_ > 0.5f ? "電源を切る" : "電源を入れる"))
	{
		SetPower(powerTarget_ < 0.5f);
	}
#endif
}

void TvScreen::ShowImage(int textureHandle)
{
	if (textureHandle == -1)
	{
		return;
	}
	pendingTexture_ = textureHandle;
	switchTimer_ = SWITCH_TIME;
	if (textureHandle != idleTexture_)
	{
		++contentVersion_;
	}
}

int TvScreen::GetContentVersion() const
{
	return contentVersion_;
}

Vector3 TvScreen::GetScreenCenter() const
{
	return GetTransform()->TransformPoint(screenCenterLocal_);
}

void TvScreen::ShowIdle()
{
	ShowImage(idleTexture_);
}

void TvScreen::SetStatic(float amount)
{
	baseStatic_ = Mathf::Clamp01(amount);
}

void TvScreen::SetTimer(float ratio)
{
	timer_ = Mathf::Clamp01(ratio);
}

void TvScreen::HideTimer()
{
	timer_ = -1.0f;
}

void TvScreen::SetPower(bool isOn)
{
	powerTarget_ = isOn ? 1.0f : 0.0f;
}

void TvScreen::SetBrightnessScale(float scale)
{
	brightnessScale_ = Mathf::Max(scale, 0.0f);
}

void TvScreen::ApplyMaterial()
{
	if (screen_ == nullptr)
	{
		return;
	}
	// 切り替えの砂嵐は、真ん中でいちばん強い山の形にする
	const float switchProgress = switchTimer_ > 0.0f ? 1.0f - switchTimer_ / SWITCH_TIME : 1.0f;
	const float switchStatic = std::sin(switchProgress * Mathf::PI);
	screen_->SetFloat(STATIC, Mathf::Max(baseStatic_, switchStatic));
	screen_->SetFloat(POWER, power_);
	screen_->SetFloat(TIMER, timer_);
	screen_->SetFloat(BRIGHTNESS, brightness_ * brightnessScale_);
	screen_->SetFloat(CURVATURE, curvature_);
	screen_->SetFloat(SCANLINE_STRENGTH, scanlineStrength_);
	screen_->SetFloat(MASK_STRENGTH, maskStrength_);
}
