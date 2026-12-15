#include "Engine/Scene/Transform.h"

#include <algorithm>
#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Transform::Transform()
{
}

Transform::~Transform()
{
}

const char* Transform::GetTypeName() const
{
	return "Transform";
}

void Transform::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::DragFloat3("位置", &localPosition_.x, 0.05f);

	Vector3 euler = localRotation_.GetEulerAngles();
	// 0〜360 だと 0 付近をまたいだとき見づらいので -180〜180 で表示する
	if (euler.x > 180.0f) { euler.x -= 360.0f; }
	if (euler.y > 180.0f) { euler.y -= 360.0f; }
	if (euler.z > 180.0f) { euler.z -= 360.0f; }
	if (ImGui::DragFloat3("回転", &euler.x, 0.5f))
	{
		localRotation_ = Quaternion::Euler(euler);
	}

	ImGui::DragFloat3("スケール", &localScale_.x, 0.02f);

	if (parent_ != nullptr)
	{
		const Vector3 worldPosition = GetPosition();
		ImGui::TextDisabled("ワールド位置 (%.2f, %.2f, %.2f)", worldPosition.x, worldPosition.y, worldPosition.z);
	}
#endif
}

Vector3 Transform::GetPosition() const
{
	return parent_ != nullptr ? parent_->TransformPoint(localPosition_) : localPosition_;
}

void Transform::SetPosition(const Vector3& position)
{
	localPosition_ = parent_ != nullptr ? parent_->InverseTransformPoint(position) : position;
}

Vector3 Transform::GetLocalPosition() const
{
	return localPosition_;
}

void Transform::SetLocalPosition(const Vector3& localPosition)
{
	localPosition_ = localPosition;
}

Quaternion Transform::GetRotation() const
{
	return parent_ != nullptr ? parent_->GetRotation() * localRotation_ : localRotation_;
}

void Transform::SetRotation(const Quaternion& rotation)
{
	localRotation_ = parent_ != nullptr
		? (Quaternion::Inverse(parent_->GetRotation()) * rotation).Normalized()
		: rotation.Normalized();
}

Quaternion Transform::GetLocalRotation() const
{
	return localRotation_;
}

void Transform::SetLocalRotation(const Quaternion& localRotation)
{
	localRotation_ = localRotation.Normalized();
}

Vector3 Transform::GetEulerAngles() const
{
	return GetRotation().GetEulerAngles();
}

void Transform::SetEulerAngles(const Vector3& eulerAngles)
{
	SetRotation(Quaternion::Euler(eulerAngles));
}

Vector3 Transform::GetLocalScale() const
{
	return localScale_;
}

void Transform::SetLocalScale(const Vector3& localScale)
{
	localScale_ = localScale;
}

Vector3 Transform::GetLossyScale() const
{
	return parent_ != nullptr ? Vector3::Scale(parent_->GetLossyScale(), localScale_) : localScale_;
}

Vector3 Transform::GetForward() const
{
	return GetRotation() * Vector3::FORWARD;
}

Vector3 Transform::GetRight() const
{
	return GetRotation() * Vector3::RIGHT;
}

Vector3 Transform::GetUp() const
{
	return GetRotation() * Vector3::UP;
}

void Transform::LookAt(const Vector3& target, const Vector3& up)
{
	const Vector3 direction = target - GetPosition();
	if (direction.SqrMagnitude() > 1.0e-8f)
	{
		SetRotation(Quaternion::LookRotation(direction, up));
	}
}

void Transform::Translate(const Vector3& translation)
{
	SetPosition(GetPosition() + translation);
}

void Transform::Rotate(const Vector3& eulerAngles)
{
	localRotation_ = (localRotation_ * Quaternion::Euler(eulerAngles)).Normalized();
}

Vector3 Transform::TransformPoint(const Vector3& point) const
{
	return GetPosition() + GetRotation() * Vector3::Scale(GetLossyScale(), point);
}

Vector3 Transform::InverseTransformPoint(const Vector3& point) const
{
	const Vector3 local = Quaternion::Inverse(GetRotation()) * (point - GetPosition());
	const Vector3 scale = GetLossyScale();
	return Vector3(
		scale.x != 0.0f ? local.x / scale.x : 0.0f,
		scale.y != 0.0f ? local.y / scale.y : 0.0f,
		scale.z != 0.0f ? local.z / scale.z : 0.0f);
}

Vector3 Transform::TransformDirection(const Vector3& direction) const
{
	return GetRotation() * direction;
}

Vector3 Transform::InverseTransformDirection(const Vector3& direction) const
{
	return Quaternion::Inverse(GetRotation()) * direction;
}

Transform* Transform::GetParent() const
{
	return parent_;
}

void Transform::SetParent(Transform* parent, bool worldPositionStays)
{
	if (parent == parent_ || parent == this)
	{
		return;
	}

	// 自分の子孫を親にすると循環するので断る
	for (Transform* ancestor = parent; ancestor != nullptr; ancestor = ancestor->parent_)
	{
		if (ancestor == this)
		{
			return;
		}
	}

	const Vector3 worldPosition = GetPosition();
	const Quaternion worldRotation = GetRotation();
	const Vector3 worldScale = GetLossyScale();

	if (parent_ != nullptr)
	{
		parent_->RemoveChild(this);
	}
	parent_ = parent;
	if (parent_ != nullptr)
	{
		parent_->children_.push_back(this);
	}

	if (worldPositionStays)
	{
		SetPosition(worldPosition);
		SetRotation(worldRotation);
		const Vector3 parentScale = parent_ != nullptr ? parent_->GetLossyScale() : Vector3::ONE;
		localScale_ = Vector3(
			parentScale.x != 0.0f ? worldScale.x / parentScale.x : worldScale.x,
			parentScale.y != 0.0f ? worldScale.y / parentScale.y : worldScale.y,
			parentScale.z != 0.0f ? worldScale.z / parentScale.z : worldScale.z);
	}
}

const std::vector<Transform*>& Transform::GetChildren() const
{
	return children_;
}

void Transform::DetachFromHierarchy()
{
	if (parent_ != nullptr)
	{
		parent_->RemoveChild(this);
		parent_ = nullptr;
	}
	for (Transform* child : children_)
	{
		child->parent_ = nullptr;
	}
	children_.clear();
}

void Transform::RemoveChild(Transform* child)
{
	children_.erase(std::remove(children_.begin(), children_.end(), child), children_.end());
}
