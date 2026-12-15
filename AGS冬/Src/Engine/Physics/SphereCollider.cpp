#include "Engine/Physics/SphereCollider.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

SphereCollider::SphereCollider(float radius)
	: radius_(radius)
{
}

const char* SphereCollider::GetTypeName() const
{
	return "SphereCollider";
}

void SphereCollider::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	Collider::OnInspectorGUI();
	ImGui::DragFloat("半径", &radius_, 0.01f, 0.0f, 100.0f);
#endif
}

CollisionShape SphereCollider::GetWorldShape() const
{
	return Narrowphase::MakeSphere(GetWorldCenter(), GetWorldRadius());
}

void SphereCollider::DrawGizmo(const Color& color) const
{
	Gizmos::SetColor(color);
	Gizmos::DrawWireSphere(GetWorldCenter(), GetWorldRadius());
}

float SphereCollider::GetRadius() const
{
	return radius_;
}

void SphereCollider::SetRadius(float radius)
{
	radius_ = radius;
}

float SphereCollider::GetWorldRadius() const
{
	const Vector3 scale = GetTransform()->GetLossyScale();
	return radius_ * Mathf::Max(Mathf::Abs(scale.x), Mathf::Max(Mathf::Abs(scale.y), Mathf::Abs(scale.z)));
}
