#include "Engine/Rendering/ColorAdjustments.h"

#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Shader.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

ColorAdjustments::ColorAdjustments()
{
}

const char* ColorAdjustments::GetTypeName() const
{
	return "ColorAdjustments";
}

void ColorAdjustments::Awake()
{
	material_.SetShader(Shader::FindPostEffect(SHADER_NAME));
	LoadParameters();
}

void ColorAdjustments::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("色相（度）", &hueShift_, -180.0f, 180.0f);
	ImGui::SliderFloat("彩度", &saturation_, -1.0f, 1.0f);
	ImGui::SliderFloat("明るさ", &brightness_, -1.0f, 1.0f);
	ImGui::SliderFloat("コントラスト", &contrast_, -1.0f, 0.95f);
	ImGui::SliderFloat("ガンマ", &gamma_, 0.2f, 3.0f);
	if (ImGui::Button("元に戻す"))
	{
		hueShift_ = 0.0f;
		saturation_ = 0.0f;
		brightness_ = 0.0f;
		contrast_ = 0.0f;
		gamma_ = 1.0f;
	}
#endif
}

void ColorAdjustments::Render(int source, int destination)
{
	material_.SetFloat("_HueShift", hueShift_);
	material_.SetFloat("_Saturation", saturation_);
	material_.SetFloat("_Brightness", brightness_);
	material_.SetFloat("_Contrast", contrast_);
	material_.SetFloat("_Gamma", gamma_);
	Blit(source, destination, material_);
}

bool ColorAdjustments::HasParameters() const
{
	return true;
}

void ColorAdjustments::ToJson(nlohmann::json& json) const
{
	json["hueShift"] = hueShift_;
	json["saturation"] = saturation_;
	json["brightness"] = brightness_;
	json["contrast"] = contrast_;
	json["gamma"] = gamma_;
}

void ColorAdjustments::FromJson(const nlohmann::json& json)
{
	hueShift_ = json.value("hueShift", hueShift_);
	saturation_ = json.value("saturation", saturation_);
	brightness_ = json.value("brightness", brightness_);
	contrast_ = json.value("contrast", contrast_);
	gamma_ = json.value("gamma", gamma_);
}

void ColorAdjustments::SetSaturation(float saturation)
{
	saturation_ = saturation;
}

void ColorAdjustments::SetBrightness(float brightness)
{
	brightness_ = brightness;
}

void ColorAdjustments::SetContrast(float contrast)
{
	contrast_ = contrast;
}
