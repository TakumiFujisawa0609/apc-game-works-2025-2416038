#include "Engine/Physics/PhysicsWorld.h"

#include <algorithm>
#include <functional>
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/Collider.h"
#include "Engine/Physics/CollisionLayer.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Scene/GameObject.h"

PhysicsWorld::PhysicsWorld()
	: tree_(PROXY_MARGIN)
{
}

PhysicsWorld::~PhysicsWorld()
{
}

void PhysicsWorld::AddCollider(Collider* collider)
{
	if (Contains(collider))
	{
		return;
	}
	colliders_.push_back(collider);
	collider->proxyId_ = tree_.CreateProxy(collider->GetBounds(), collider);
}

void PhysicsWorld::RemoveCollider(Collider* collider)
{
	if (!Contains(collider))
	{
		return;
	}
	tree_.DestroyProxy(collider->proxyId_);
	collider->proxyId_ = DynamicAabbTree::NULL_NODE;
	colliders_.erase(std::remove(colliders_.begin(), colliders_.end(), collider), colliders_.end());

	// 消えた物との組は、出た通知をせずに忘れる（Unity と同じ）
	triggerPairs_.erase(std::remove_if(triggerPairs_.begin(), triggerPairs_.end(), [collider](const TriggerPair& pair)
	{
		return pair.a == collider || pair.b == collider;
	}), triggerPairs_.end());
}

bool PhysicsWorld::Contains(const Collider* collider) const
{
	return std::find(colliders_.begin(), colliders_.end(), collider) != colliders_.end();
}

void PhysicsWorld::UpdateCollider(Collider* collider)
{
	if (collider->proxyId_ != DynamicAabbTree::NULL_NODE)
	{
		tree_.MoveProxy(collider->proxyId_, collider->GetBounds());
	}
}

void PhysicsWorld::SyncTransforms()
{
	// Transform は変わったかどうかを覚えていないので、全部の箱を計算し直す（太らせた箱の中なら木は変わらない）。
	// 本格的なエンジンでは、Transform の「変わった」印を見て、動いた物だけを更新する
	for (Collider* collider : colliders_)
	{
		UpdateCollider(collider);
	}
}

void PhysicsWorld::UpdateTriggers()
{
	// 1. 広域判定：動く物（CharacterController）の箱と重なる物を探す。止まっている物どうしは調べない
	std::vector<TriggerPair> current;
	for (Collider* mover : colliders_)
	{
		if (mover->IsStatic())
		{
			continue;
		}
		const CollisionShape moverShape = mover->GetWorldShape();
		QueryBounds(Narrowphase::ComputeBounds(moverShape), queryBuffer_);
		for (Collider* other : queryBuffer_)
		{
			// どちらかがトリガーで、レイヤーが当たる組だけ
			if (other == mover || (!mover->IsTrigger() && !other->IsTrigger())
				|| !CollisionLayer::CanCollide(mover->GetLayer(), other->GetLayer()))
			{
				continue;
			}
			// 2. 詳細判定：本当の形で重なっているか
			if (!Narrowphase::Overlaps(moverShape, other->GetWorldShape()))
			{
				continue;
			}
			TriggerPair pair = std::less<Collider*>()(mover, other) ? TriggerPair{ mover, other } : TriggerPair{ other, mover };
			if (!ContainsPair(current, pair))
			{
				current.push_back(pair);
			}
		}
	}

	// 3. 前のフレームと比べて、入った組と出た組を求める
	std::vector<TriggerPair> entered;
	std::vector<TriggerPair> exited;
	for (const TriggerPair& pair : current)
	{
		if (!ContainsPair(triggerPairs_, pair))
		{
			entered.push_back(pair);
		}
	}
	for (const TriggerPair& pair : triggerPairs_)
	{
		if (!ContainsPair(current, pair))
		{
			exited.push_back(pair);
		}
	}

	// 4. 記録を先に更新してから通知する（通知の中で物が消えたり無効になったりしてもよいように、
	//    通知の直前に、まだ登録されているかを確かめる）
	triggerPairs_ = std::move(current);
	stats_.triggerPairCount = static_cast<int>(triggerPairs_.size());
	for (const TriggerPair& pair : entered)
	{
		if (Contains(pair.a) && Contains(pair.b))
		{
			pair.a->GetGameObject()->SendTriggerEnter(pair.b);
			pair.b->GetGameObject()->SendTriggerEnter(pair.a);
		}
	}
	for (const TriggerPair& pair : exited)
	{
		if (Contains(pair.a) && Contains(pair.b))
		{
			pair.a->GetGameObject()->SendTriggerExit(pair.b);
			pair.b->GetGameObject()->SendTriggerExit(pair.a);
		}
	}
}

void PhysicsWorld::QueryBounds(const Bounds& bounds, std::vector<Collider*>& outColliders)
{
	outColliders.clear();
	tree_.Query(bounds, [this, &outColliders](int proxyId)
	{
		outColliders.push_back(static_cast<Collider*>(tree_.GetUserData(proxyId)));
		return true;
	});
	++stats_.queryCount;
	stats_.candidateCount += static_cast<int>(outColliders.size());
	stats_.bruteForceCount += static_cast<int>(colliders_.size());
}

bool PhysicsWorld::Raycast(const Vector3& origin, const Vector3& direction, float maxDistance, unsigned int layerMask, RaycastHit& outHit)
{
	// レイが通る箱の物だけを調べ、当たったら最大距離を縮めて、それより遠い箱を調べないようにする
	bool isHit = false;
	int candidates = 0;
	tree_.RayCast(origin, direction, maxDistance, [&](int proxyId, float currentMaxDistance)
	{
		Collider* collider = static_cast<Collider*>(tree_.GetUserData(proxyId));
		if (!IsTarget(collider, layerMask, false))
		{
			return currentMaxDistance;
		}
		++candidates;
		float distance = 0.0f;
		Vector3 normal;
		if (!Narrowphase::Raycast(collider->GetWorldShape(), origin, direction, currentMaxDistance, distance, normal))
		{
			return currentMaxDistance;
		}
		outHit.distance = distance;
		outHit.normal = normal;
		outHit.point = origin + direction * distance;
		outHit.collider = collider;
		isHit = true;
		// 0 だと打ち切りになるので、始点で当たったときも少しだけ残す
		return Mathf::Max(distance, 1.0e-6f);
	});
	++stats_.queryCount;
	stats_.candidateCount += candidates;
	stats_.bruteForceCount += static_cast<int>(colliders_.size());
	return isHit;
}

bool PhysicsWorld::SphereCast(const Vector3& origin, float radius, const Vector3& direction, float maxDistance, unsigned int layerMask, RaycastHit& outHit)
{
	// 広域判定：球が通る範囲全体を囲む箱で、調べる物を先に絞る
	Bounds swept(origin, origin);
	swept.Encapsulate(origin + direction * maxDistance);
	QueryBounds(swept.Expanded(radius), queryBuffer_);
	std::vector<Collider*> candidates;
	for (Collider* collider : queryBuffer_)
	{
		if (IsTarget(collider, layerMask, false))
		{
			candidates.push_back(collider);
		}
	}
	if (candidates.empty())
	{
		return false;
	}

	// 詳細判定：少しずつ進めて重なりを調べ、重なったら二分探索で当たる直前まで詰める
	const float step = Mathf::Max(radius * 0.5f, SPHERE_CAST_MIN_STEP);
	RaycastHit hit;
	if (CheckSphere(candidates, origin, radius, hit))
	{
		// 始点で既に重なっている
		hit.distance = 0.0f;
		outHit = hit;
		return true;
	}
	float previous = 0.0f;
	while (previous < maxDistance)
	{
		const float current = Mathf::Min(previous + step, maxDistance);
		if (CheckSphere(candidates, origin + direction * current, radius, hit))
		{
			float low = previous;
			float high = current;
			for (int i = 0; i < SPHERE_CAST_REFINE_ITERATIONS; ++i)
			{
				const float middle = (low + high) * 0.5f;
				RaycastHit middleHit;
				if (CheckSphere(candidates, origin + direction * middle, radius, middleHit))
				{
					high = middle;
					hit = middleHit;
				}
				else
				{
					low = middle;
				}
			}
			hit.distance = low;
			outHit = hit;
			return true;
		}
		previous = current;
	}
	return false;
}

std::vector<Collider*> PhysicsWorld::OverlapShape(const CollisionShape& shape, unsigned int layerMask, bool includeTriggers)
{
	std::vector<Collider*> result;
	QueryBounds(Narrowphase::ComputeBounds(shape), queryBuffer_);
	for (Collider* collider : queryBuffer_)
	{
		if (IsTarget(collider, layerMask, includeTriggers) && Narrowphase::Overlaps(shape, collider->GetWorldShape()))
		{
			result.push_back(collider);
		}
	}
	return result;
}

const std::vector<Collider*>& PhysicsWorld::GetColliders() const
{
	return colliders_;
}

const DynamicAabbTree& PhysicsWorld::GetTree() const
{
	return tree_;
}

const PhysicsStats& PhysicsWorld::GetStats() const
{
	return stats_;
}

void PhysicsWorld::ResetStats()
{
	const int triggerPairCount = stats_.triggerPairCount;
	stats_ = PhysicsStats();
	stats_.triggerPairCount = triggerPairCount;
}

bool PhysicsWorld::CheckSphere(const std::vector<Collider*>& candidates, const Vector3& center, float radius, RaycastHit& outHit)
{
	const CollisionShape sphere = Narrowphase::MakeSphere(center, radius);
	bool isHit = false;
	float deepest = 0.0f;
	for (Collider* collider : candidates)
	{
		Vector3 normal;
		Vector3 point;
		float depth = 0.0f;
		if (Narrowphase::ComputePenetration(sphere, collider->GetWorldShape(), normal, depth, point) && depth > deepest)
		{
			deepest = depth;
			outHit.normal = normal;
			outHit.point = point;
			outHit.collider = collider;
			isHit = true;
		}
	}
	return isHit;
}

bool PhysicsWorld::IsTarget(const Collider* collider, unsigned int layerMask, bool includeTriggers)
{
	return (includeTriggers || !collider->IsTrigger()) && (CollisionLayer::ToMask(collider->GetLayer()) & layerMask) != 0;
}

bool PhysicsWorld::ContainsPair(const std::vector<TriggerPair>& pairs, const TriggerPair& pair)
{
	return std::any_of(pairs.begin(), pairs.end(), [&pair](const TriggerPair& other)
	{
		return other.a == pair.a && other.b == pair.b;
	});
}
