#include "Engine/Rendering/Vignette.h"

#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Shader.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Vignette::Vignette()
{
}

const char* Vignette::GetTypeName() const
{
	return "Vignette";
}

void Vignette::Awake()
{
	material_.SetShader(Shader::FindPostEffect(SHADER_NAME));
	LoadParameters();
}

void Vignette::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("強さ", &intensity_, 0.0f, 1.0f);
	ImGui::SliderFloat("なめらかさ", &smoothness_, 0.05f, 1.0f);
	ImGui::ColorEdit3("色", &color_.r);
#endif
}

void Vignette::Render(int source, int destination)
{
	material_.SetColor("_VignetteColor", color_);
	material_.SetFloat("_Intensity", intensity_);
	material_.SetFloat("_Smoothness", smoothness_);
	material_.SetFloat("_InnerRadius", INNER_RADIUS);
	Blit(source, destination, material_);
}

bool Vignette::HasParameters() const
{
	return true;
}

void Vignette::ToJson(nlohmann::json& json) const
{
	json["intensity"] = intensity_;
	json["smoothness"] = smoothness_;
	json["color"] = nlohmann::json::array({ color_.r, color_.g, color_.b });
}

void Vignette::FromJson(const nlohmann::json& json)
{
	intensity_ = json.value("intensity", intensity_);
	smoothness_ = json.value("smoothness", smoothness_);
	if (json.contains("color") && json["color"].is_array() && json["color"].size() == 3)
	{
		const nlohmann::json& color = json["color"];
		color_ = Color(color[0].get<float>(), color[1].get<float>(), color[2].get<float>());
	}
}

void Vignette::SetIntensity(float intensity)
{
	intensity_ = intensity;
}

float Vignette::GetIntensity() const
{
	return intensity_;
}

void Vignette::SetColor(const Color& color)
{
	color_ = color;
}

Color Vignette::GetColor() const
{
	return color_;
}

