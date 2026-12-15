#include "Engine/Physics/Collider.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Collider::Collider()
{
}

Collider::~Collider()
{
}

void Collider::OnEnable()
{
	if (PhysicsWorld* world = GetWorld())
	{
		world->AddCollider(this);
	}
}

void Collider::OnDisable()
{
	if (PhysicsWorld* world = GetWorld())
	{
		world->RemoveCollider(this);
	}
}

void Collider::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Checkbox("トリガー", &isTrigger_);
	ImGui::DragFloat3("中心", &center_.x, 0.02f);
#endif
}

bool Collider::IsStatic() const
{
	return true;
}

Bounds Collider::GetBounds() const
{
	return Narrowphase::ComputeBounds(GetWorldShape());
}

bool Collider::IsTrigger() const
{
	return isTrigger_;
}

void Collider::SetTrigger(bool isTrigger)
{
	isTrigger_ = isTrigger;
}

Vector3 Collider::GetCenter() const
{
	return center_;
}

void Collider::SetCenter(const Vector3& center)
{
	center_ = center;
}

Vector3 Collider::GetWorldCenter() const
{
	return GetTransform()->TransformPoint(center_);
}

int Collider::GetLayer() const
{
	return GetGameObject()->GetLayer();
}

PhysicsWorld* Collider::GetWorld() const
{
	Scene* scene = GetGameObject()->GetScene();
	return scene != nullptr ? &scene->GetPhysicsWorld() : nullptr;
}
