#include "Engine/Physics/Physics.h"

#include "Engine/Core/EngineConfig.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneManager.h"

Vector3 Physics::gravity_ = Vector3(0.0f, -9.81f, 0.0f);
std::vector<PhysicsCastRecord> Physics::castRecords_;

Vector3 Physics::GetGravity()
{
	return gravity_;
}

void Physics::SetGravity(const Vector3& gravity)
{
	gravity_ = gravity;
}

bool Physics::Raycast(const Vector3& origin, const Vector3& direction, RaycastHit& outHit, float maxDistance, unsigned int layerMask)
{
	PhysicsWorld* world = GetWorld();
	const Vector3 normalizedDirection = direction.Normalized();
	if (world == nullptr || normalizedDirection.SqrMagnitude() < 0.5f)
	{
		return false;
	}

	RaycastHit hit;
	const bool isHit = world->Raycast(origin, normalizedDirection, maxDistance, layerMask, hit);
	if (isHit)
	{
		outHit = hit;
	}

	PhysicsCastRecord record;
	record.origin = origin;
	record.isHit = isHit;
	record.end = isHit ? hit.point : origin + normalizedDirection * Mathf::Min(maxDistance, 100.0f);
	record.hitNormal = isHit ? hit.normal : Vector3::ZERO;
	RecordCast(record);
	return isHit;
}

bool Physics::SphereCast(const Vector3& origin, float radius, const Vector3& direction, RaycastHit& outHit, float maxDistance, unsigned int layerMask)
{
	PhysicsWorld* world = GetWorld();
	const Vector3 normalizedDirection = direction.Normalized();
	if (world == nullptr || normalizedDirection.SqrMagnitude() < 0.5f)
	{
		return false;
	}

	RaycastHit hit;
	const bool isHit = world->SphereCast(origin, radius, normalizedDirection, maxDistance, layerMask, hit);
	if (isHit)
	{
		outHit = hit;
	}

	PhysicsCastRecord record;
	record.origin = origin;
	record.radius = radius;
	record.isHit = isHit;
	record.end = origin + normalizedDirection * (isHit ? hit.distance : maxDistance);
	record.hitNormal = isHit ? hit.normal : Vector3::ZERO;
	RecordCast(record);
	return isHit;
}

std::vector<Collider*> Physics::OverlapCapsule(const Vector3& start, const Vector3& end, float radius, unsigned int layerMask, bool includeTriggers)
{
	PhysicsWorld* world = GetWorld();
	if (world == nullptr)
	{
		return {};
	}
	return world->OverlapShape(Narrowphase::MakeCapsule(start, end, radius), layerMask, includeTriggers);
}

const std::vector<Collider*>& Physics::GetColliders()
{
	static const std::vector<Collider*> EMPTY;
	PhysicsWorld* world = GetWorld();
	return world != nullptr ? world->GetColliders() : EMPTY;
}

PhysicsWorld* Physics::GetWorld()
{
	Scene* scene = SceneManager::GetActiveScene();
	return scene != nullptr ? &scene->GetPhysicsWorld() : nullptr;
}

const std::vector<PhysicsCastRecord>& Physics::GetCastRecords()
{
	return castRecords_;
}

void Physics::ClearCastRecords()
{
	castRecords_.clear();
}

void Physics::RecordCast(const PhysicsCastRecord& record)
{
#ifdef USE_DEBUG_TOOLS
	if (castRecords_.size() < MAX_CAST_RECORDS)
	{
		castRecords_.push_back(record);
	}
#endif
}
