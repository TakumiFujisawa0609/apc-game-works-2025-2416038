#include "Engine/Rendering/Camera.h"

#include <DxLib.h>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/RenderView.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Camera* Camera::main_ = nullptr;

Camera::Camera()
{
}

Camera::~Camera()
{
	if (main_ == this)
	{
		main_ = nullptr;
	}
}

const char* Camera::GetTypeName() const
{
	return "Camera";
}

void Camera::OnEnable()
{
	if (main_ == nullptr)
	{
		main_ = this;
	}
}

void Camera::OnDisable()
{
	if (main_ == this)
	{
		main_ = nullptr;
	}
}

void Camera::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::SliderFloat("画角(度)", &fieldOfView_, 10.0f, 120.0f);
	ImGui::DragFloat("Near", &nearClip_, 0.01f, 0.01f, farClip_);
	ImGui::DragFloat("Far", &farClip_, 1.0f, nearClip_, 5000.0f);
	ImGui::ColorEdit3("背景色", &backgroundColor_.r);
	ImGui::Text("メインカメラ: %s", main_ == this ? "はい" : "いいえ");
#endif
}

Camera* Camera::GetMain()
{
	return main_;
}

void Camera::Apply() const
{
	const Transform* transform = GetTransform();
	const Vector3 position = transform->GetPosition();
	const Vector3 target = position + transform->GetForward();

	SetCameraNearFar(nearClip_, farClip_);
	SetupCamera_Perspective(fieldOfView_ * Mathf::DEG2RAD);
	SetCameraPositionAndTargetAndUpVec(position.ToDxVector(), target.ToDxVector(), transform->GetUp().ToDxVector());
}

RenderView Camera::CreateRenderView() const
{
	const Transform* transform = GetTransform();
	RenderView view;
	view.position = transform->GetPosition();
	view.forward = transform->GetForward();
	view.right = transform->GetRight();
	view.up = transform->GetUp();
	view.farClip = farClip_;
	view.frustum = Frustum::FromMatrix(MMult(GetCameraViewMatrix(), GetCameraProjectionMatrix()));
	return view;
}

float Camera::GetFieldOfView() const
{
	return fieldOfView_;
}

void Camera::SetFieldOfView(float fieldOfView)
{
	fieldOfView_ = fieldOfView;
}

void Camera::SetClipPlanes(float nearClip, float farClip)
{
	nearClip_ = nearClip;
	farClip_ = farClip;
}

Color Camera::GetBackgroundColor() const
{
	return backgroundColor_;
}

void Camera::SetBackgroundColor(const Color& color)
{
	backgroundColor_ = color;
}
