#include "Game/Camera/CameraOrbit.h"

#include <cmath>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

CameraOrbit::CameraOrbit(const Vector3& center, float radius, float height, float speed)
	: center_(center)
	, radius_(radius)
	, height_(height)
	, speed_(speed)
{
}

const char* CameraOrbit::GetTypeName() const
{
	return "CameraOrbit";
}

void CameraOrbit::Start()
{
	Apply();
}

void CameraOrbit::LateUpdate()
{
	angle_ = Mathf::Repeat(angle_ + speed_ * Time::GetDeltaTime(), 360.0f);
	Apply();
}

void CameraOrbit::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::DragFloat3("見る点", &center_.x, 0.05f);
	ImGui::DragFloat("半径", &radius_, 0.05f, 0.5f, 100.0f);
	ImGui::DragFloat("高さ", &height_, 0.05f);
	ImGui::DragFloat("速さ（度/秒）", &speed_, 0.5f);
	ImGui::SliderFloat("角度", &angle_, 0.0f, 360.0f);
#endif
}

void CameraOrbit::Apply()
{
	const float radian = angle_ * Mathf::DEG2RAD;
	Transform* transform = GetTransform();
	transform->SetPosition(center_ + Vector3(std::sin(radian) * radius_, height_, -std::cos(radian) * radius_));
	transform->LookAt(center_);
}
