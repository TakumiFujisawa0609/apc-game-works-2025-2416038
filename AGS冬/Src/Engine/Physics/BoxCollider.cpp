#include "Engine/Physics/BoxCollider.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

BoxCollider::BoxCollider(const Vector3& size)
	: size_(size)
{
}

const char* BoxCollider::GetTypeName() const
{
	return "BoxCollider";
}

void BoxCollider::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	Collider::OnInspectorGUI();
	ImGui::DragFloat3("サイズ", &size_.x, 0.02f, 0.0f, 1000.0f);
#endif
}

CollisionShape BoxCollider::GetWorldShape() const
{
	return Narrowphase::MakeBox(GetWorldCenter(), GetTransform()->GetRotation(), GetWorldHalfExtents());
}

void BoxCollider::DrawGizmo(const Color& color) const
{
	Gizmos::SetColor(color);
	Gizmos::DrawWireBox(GetWorldCenter(), GetTransform()->GetRotation(), GetWorldHalfExtents() * 2.0f);
}

Vector3 BoxCollider::GetSize() const
{
	return size_;
}

void BoxCollider::SetSize(const Vector3& size)
{
	size_ = size;
}

Vector3 BoxCollider::GetWorldHalfExtents() const
{
	const Vector3 scaled = Vector3::Scale(size_, GetTransform()->GetLossyScale()) * 0.5f;
	return Vector3(Mathf::Abs(scaled.x), Mathf::Abs(scaled.y), Mathf::Abs(scaled.z));
}
