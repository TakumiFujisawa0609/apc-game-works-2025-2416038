#include "Engine/Physics/CapsuleCollider.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

CapsuleCollider::CapsuleCollider(float radius, float height)
	: radius_(radius), height_(height)
{
}

const char* CapsuleCollider::GetTypeName() const
{
	return "CapsuleCollider";
}

void CapsuleCollider::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	Collider::OnInspectorGUI();
	ImGui::DragFloat("半径", &radius_, 0.01f, 0.0f, 100.0f);
	ImGui::DragFloat("高さ", &height_, 0.01f, 0.0f, 100.0f);
#endif
}

CollisionShape CapsuleCollider::GetWorldShape() const
{
	Vector3 start;
	Vector3 end;
	float radius = 0.0f;
	GetWorldCapsule(start, end, radius);
	return Narrowphase::MakeCapsule(start, end, radius);
}

void CapsuleCollider::DrawGizmo(const Color& color) const
{
	Vector3 start;
	Vector3 end;
	float radius = 0.0f;
	GetWorldCapsule(start, end, radius);
	Gizmos::SetColor(color);
	Gizmos::DrawWireCapsule(start, end, radius);
}

float CapsuleCollider::GetRadius() const
{
	return radius_;
}

void CapsuleCollider::SetRadius(float radius)
{
	radius_ = radius;
}

float CapsuleCollider::GetHeight() const
{
	return height_;
}

void CapsuleCollider::SetHeight(float height)
{
	height_ = height;
}

void CapsuleCollider::GetWorldCapsule(Vector3& outStart, Vector3& outEnd, float& outRadius) const
{
	const Transform* transform = GetTransform();
	const Vector3 scale = transform->GetLossyScale();
	outRadius = radius_ * Mathf::Max(Mathf::Abs(scale.x), Mathf::Abs(scale.z));
	const float halfHeight = Mathf::Max(height_ * Mathf::Abs(scale.y) * 0.5f, outRadius);
	const Vector3 up = transform->GetUp();
	const Vector3 center = GetWorldCenter();
	outStart = center - up * (halfHeight - outRadius);
	outEnd = center + up * (halfHeight - outRadius);
}
