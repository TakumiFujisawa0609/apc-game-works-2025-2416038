#include "Game/Title/WaypointPatrol.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

WaypointPatrol::WaypointPatrol(const std::vector<Vector3>& waypoints, float speed)
	: waypoints_(waypoints)
	, speed_(speed)
{
}

const char* WaypointPatrol::GetTypeName() const
{
	return "WaypointPatrol";
}

void WaypointPatrol::Start()
{
	Restart();
}

void WaypointPatrol::Update()
{
	if (waypoints_.size() < 2)
	{
		return;
	}
	const float deltaTime = Time::GetDeltaTime();
	Transform* transform = GetTransform();
	const Vector3 position = transform->GetPosition();

	Vector3 toTarget = waypoints_[targetIndex_] - position;
	toTarget.y = 0.0f;
	if (toTarget.Magnitude() <= ARRIVE_DISTANCE)
	{
		++targetIndex_;
		if (targetIndex_ >= static_cast<int>(waypoints_.size()))
		{
			Restart();
			return;
		}
		toTarget = waypoints_[targetIndex_] - position;
		toTarget.y = 0.0f;
	}

	// まっすぐ向かう。向きは少しずつ回す（角で急に向きが変わると不自然なので）
	const Vector3 direction = toTarget.Normalized();
	transform->SetPosition(position + direction * (speed_ * deltaTime));
	const Quaternion target = Quaternion::LookRotation(direction, Vector3::UP);
	transform->SetRotation(Quaternion::RotateTowards(transform->GetRotation(), target, TURN_SPEED * deltaTime));
}

void WaypointPatrol::OnDrawGizmos()
{
	Gizmos::SetColor(Color::CYAN);
	for (size_t i = 0; i < waypoints_.size(); ++i)
	{
		Gizmos::DrawWireSphere(waypoints_[i], ARRIVE_DISTANCE);
		if (i + 1 < waypoints_.size())
		{
			Gizmos::DrawLine(waypoints_[i], waypoints_[i + 1]);
		}
	}
}

void WaypointPatrol::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("次の点: %d / %d", targetIndex_, static_cast<int>(waypoints_.size()));
	ImGui::SliderFloat("速さ(m/秒)", &speed_, 0.0f, 15.0f);
	for (size_t i = 0; i < waypoints_.size(); ++i)
	{
		ImGui::PushID(static_cast<int>(i));
		ImGui::DragFloat3("点", &waypoints_[i].x, 0.05f);
		ImGui::PopID();
	}
#endif
}

void WaypointPatrol::Restart()
{
	if (waypoints_.empty())
	{
		return;
	}
	Transform* transform = GetTransform();
	transform->SetPosition(waypoints_[0]);
	targetIndex_ = waypoints_.size() >= 2 ? 1 : 0;
	if (waypoints_.size() >= 2)
	{
		Vector3 direction = waypoints_[1] - waypoints_[0];
		direction.y = 0.0f;
		if (direction.SqrMagnitude() > 0.0f)
		{
			transform->SetRotation(Quaternion::LookRotation(direction.Normalized(), Vector3::UP));
		}
	}
}
