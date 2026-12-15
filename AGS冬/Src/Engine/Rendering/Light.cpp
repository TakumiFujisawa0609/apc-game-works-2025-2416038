#include "Engine/Rendering/Light.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Light* Light::main_ = nullptr;

namespace
{
	// メインライトが無いときの光の向き
	const Vector3 DEFAULT_DIRECTION = Vector3(0.4f, -1.0f, 0.3f).Normalized();

	// メインライトが無いときの光の強さ
	constexpr float DEFAULT_INTENSITY = 0.6f;

	// メインライトが無いときの環境光
	const Color DEFAULT_AMBIENT = Color(0.45f, 0.45f, 0.5f);
}

Light::Light()
{
}

Light::~Light()
{
	if (main_ == this)
	{
		main_ = nullptr;
	}
}

const char* Light::GetTypeName() const
{
	return "Light";
}

void Light::OnEnable()
{
	if (main_ == nullptr)
	{
		main_ = this;
	}
}

void Light::OnDisable()
{
	if (main_ == this)
	{
		main_ = nullptr;
	}
}

void Light::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::ColorEdit3("色", &color_.r);
	ImGui::SliderFloat("強さ", &intensity_, 0.0f, 2.0f);
	ImGui::ColorEdit3("環境光", &ambientColor_.r);
#endif
}

void Light::OnDrawGizmos()
{
	const Vector3 position = GetTransform()->GetPosition();
	Gizmos::SetColor(Color::YELLOW);
	Gizmos::DrawWireSphere(position, 0.3f);
	Gizmos::DrawArrow(position, GetTransform()->GetForward() * 2.0f);
}

Light* Light::GetMain()
{
	return main_;
}

Color Light::GetMainLightColor()
{
	const Color lightColor = main_ != nullptr ? main_->color_ : Color::WHITE;
	const float intensity = main_ != nullptr ? main_->intensity_ : DEFAULT_INTENSITY;
	return Color(lightColor.r * intensity, lightColor.g * intensity, lightColor.b * intensity, 1.0f);
}

Color Light::GetMainAmbientColor()
{
	return main_ != nullptr ? main_->ambientColor_ : DEFAULT_AMBIENT;
}

Vector3 Light::GetMainDirection()
{
	if (main_ != nullptr && main_->IsActiveAndEnabled())
	{
		return main_->GetTransform()->GetForward();
	}
	return DEFAULT_DIRECTION;
}

const Color& Light::GetColor() const
{
	return color_;
}

void Light::SetColor(const Color& color)
{
	color_ = color;
}

const Color& Light::GetAmbientColor() const
{
	return ambientColor_;
}

void Light::SetAmbientColor(const Color& color)
{
	ambientColor_ = color;
}