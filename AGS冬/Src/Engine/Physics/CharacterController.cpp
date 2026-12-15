#include "Engine/Physics/CharacterController.h"

#include <algorithm>
#include <cmath>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/CollisionFlags.h"
#include "Engine/Physics/CollisionLayer.h"
#include "Engine/Physics/Narrowphase.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	/// <summary>
	/// 水平方向の長さ
	/// </summary>
	/// <param name="vector">ベクトル</param>
	/// <returns>水平方向（XZ）の長さ</returns>
	float HorizontalMagnitude(const Vector3& vector)
	{
		return std::sqrt(vector.x * vector.x + vector.z * vector.z);
	}
}

CharacterController::CharacterController()
{
	center_ = Vector3(0.0f, height_ * 0.5f, 0.0f);
}

const char* CharacterController::GetTypeName() const
{
	return "CharacterController";
}

void CharacterController::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::DragFloat3("中心", &center_.x, 0.01f);
	ImGui::DragFloat("半径", &radius_, 0.01f, 0.05f, 5.0f);
	if (ImGui::DragFloat("高さ", &height_, 0.01f, 0.1f, 10.0f))
	{
		SetHeight(height_);
	}
	ImGui::SliderFloat("坂の上限(度)", &slopeLimit_, 0.0f, 89.0f);
	ImGui::DragFloat("段差の高さ", &stepOffset_, 0.01f, 0.0f, 2.0f);

	ImGui::Separator();
	ImGui::Text("接地: %s", isGrounded_ ? "はい" : "いいえ");
	ImGui::Text("ぶつかった場所: %s%s%s%s",
		collisionFlags_ == 0 ? "なし " : "",
		(collisionFlags_ & CollisionFlags::BELOW) != 0 ? "下 " : "",
		(collisionFlags_ & CollisionFlags::SIDES) != 0 ? "横 " : "",
		(collisionFlags_ & CollisionFlags::ABOVE) != 0 ? "上 " : "");
	ImGui::Text("速度 (%.2f, %.2f, %.2f)", velocity_.x, velocity_.y, velocity_.z);
	ImGui::Text("地面の傾き %.1f 度", Vector3::Angle(groundNormal_, Vector3::UP));
	ImGui::Text("接触数 %d / 広域判定の候補 %d", static_cast<int>(contacts_.size()), static_cast<int>(candidates_.size()));
#endif
}

CollisionShape CharacterController::GetWorldShape() const
{
	Vector3 start;
	Vector3 end;
	GetCapsule(GetTransform()->GetPosition(), start, end);
	return Narrowphase::MakeCapsule(start, end, radius_);
}

bool CharacterController::IsStatic() const
{
	return false;
}

void CharacterController::DrawGizmo(const Color& color) const
{
	Vector3 start;
	Vector3 end;
	GetCapsule(GetTransform()->GetPosition(), start, end);
	Gizmos::SetColor(color);
	Gizmos::DrawWireCapsule(start, end, radius_);
}

unsigned int CharacterController::Move(const Vector3& motion)
{
	Transform* transform = GetTransform();
	const Vector3 start = transform->GetPosition();
	const bool wasGrounded = isGrounded_;

	// 0. 広域判定：この移動で触れるかもしれない物だけを先に集める（以降の詳細判定はこれだけを調べる）
	GatherCandidates(start, motion);

	// 1. 普通に動かす
	unsigned int flags = CollisionFlags::NONE;
	Vector3 groundNormal = Vector3::UP;
	std::vector<Contact> contacts;
	Vector3 position = MoveAndResolve(start, motion, flags, groundNormal, contacts);

	// 2. 横がふさがれたら段差の乗り越えを試す（上げる → 横に進む → 下ろす）
	const Vector3 horizontalMotion(motion.x, 0.0f, motion.z);
	if (stepOffset_ > 0.0f && wasGrounded && motion.y <= 0.0f
		&& (flags & CollisionFlags::SIDES) != 0 && horizontalMotion.SqrMagnitude() > 1.0e-8f)
	{
		unsigned int stepFlags = CollisionFlags::NONE;
		Vector3 stepNormal = Vector3::UP;
		std::vector<Contact> stepContacts;
		Vector3 stepPosition = MoveAndResolve(start, Vector3::UP * stepOffset_, stepFlags, stepNormal, stepContacts);
		stepPosition = MoveAndResolve(stepPosition, horizontalMotion, stepFlags, stepNormal, stepContacts);

		// 下ろすときは少しずつ探す（大きく下げると段差の角に深くめり込み、壁と判定されてしまう）
		Vector3 landPosition;
		Vector3 landNormal;
		Vector3 landPoint;
		const bool isLanded = SweepDown(stepPosition, stepOffset_ + Mathf::Max(0.0f, -motion.y), landPosition, landNormal, landPoint)
			&& IsWalkableContact(landNormal, landPoint, landNormal);

		// 歩ける面に着地できて、普通に動いたときより横に進めたなら採用
		const float plainProgress = HorizontalMagnitude(position - start);
		const float stepProgress = HorizontalMagnitude(landPosition - start);
		if (isLanded && stepProgress > plainProgress + 1.0e-3f)
		{
			position = landPosition;
			flags = (stepFlags & ~CollisionFlags::BELOW) | CollisionFlags::BELOW;
			groundNormal = landNormal;
			contacts = std::move(stepContacts);
			contacts.push_back({ landPoint, landNormal });
		}
	}

	// 3. 接地していたなら地面に吸着させる（坂や段差を下るときに浮かないように）
	if (wasGrounded && motion.y <= 0.0f && (flags & CollisionFlags::BELOW) == 0)
	{
		Vector3 snapPosition;
		Vector3 snapNormal;
		Vector3 snapPoint;
		const float snapDistance = Mathf::Max(stepOffset_, MIN_SNAP_DISTANCE);
		if (SweepDown(position, snapDistance, snapPosition, snapNormal, snapPoint) && IsWalkableContact(snapNormal, snapPoint, snapNormal))
		{
			position = snapPosition;
			flags |= CollisionFlags::BELOW;
			groundNormal = snapNormal;
			contacts.push_back({ snapPoint, snapNormal });
		}
	}

	transform->SetPosition(position);
	isGrounded_ = (flags & CollisionFlags::BELOW) != 0;
	collisionFlags_ = flags;
	groundNormal_ = isGrounded_ ? groundNormal : Vector3::UP;
	contacts_ = std::move(contacts);

	const float deltaTime = Time::GetDeltaTime();
	velocity_ = deltaTime > 0.0f ? (position - start) / deltaTime : Vector3::ZERO;

	// 動いた後の箱を広域判定に反映する（トリガーの出入りは PhysicsWorld::UpdateTriggers がまとめて調べる）
	if (PhysicsWorld* world = GetWorld())
	{
		world->UpdateCollider(this);
	}
	return flags;
}

void CharacterController::Teleport(const Vector3& position)
{
	GetTransform()->SetPosition(position);
	isGrounded_ = false;
	collisionFlags_ = CollisionFlags::NONE;
	velocity_ = Vector3::ZERO;
	groundNormal_ = Vector3::UP;
	contacts_.clear();
	if (PhysicsWorld* world = GetWorld())
	{
		world->UpdateCollider(this);
	}
}

bool CharacterController::IsGrounded() const
{
	return isGrounded_;
}

unsigned int CharacterController::GetCollisionFlags() const
{
	return collisionFlags_;
}

Vector3 CharacterController::GetVelocity() const
{
	return velocity_;
}

Vector3 CharacterController::GetGroundNormal() const
{
	return groundNormal_;
}

const std::vector<CharacterController::Contact>& CharacterController::GetContacts() const
{
	return contacts_;
}

float CharacterController::GetRadius() const
{
	return radius_;
}

void CharacterController::SetRadius(float radius)
{
	radius_ = radius;
}

float CharacterController::GetHeight() const
{
	return height_;
}

void CharacterController::SetHeight(float height)
{
	height_ = height;
	// 中心を高さの半分に置き直す（置き直さないと、作ったときの高さの半分のままになり、
	// 低くしたぶんだけカプセルの下端が足元より上にずれて、見た目が地面に埋まる）
	center_.y = height_ * 0.5f;
}

float CharacterController::GetSlopeLimit() const
{
	return slopeLimit_;
}

void CharacterController::SetSlopeLimit(float slopeLimit)
{
	slopeLimit_ = slopeLimit;
}

float CharacterController::GetStepOffset() const
{
	return stepOffset_;
}

void CharacterController::SetStepOffset(float stepOffset)
{
	stepOffset_ = stepOffset;
}

void CharacterController::GetCapsule(const Vector3& footPosition, Vector3& outStart, Vector3& outEnd) const
{
	const float halfSegment = Mathf::Max(height_ * 0.5f - radius_, 0.0f);
	const Vector3 center = footPosition + center_;
	outStart = center - Vector3::UP * halfSegment;
	outEnd = center + Vector3::UP * halfSegment;
}

Vector3 CharacterController::MoveAndResolve(const Vector3& start, const Vector3& motion, unsigned int& flags, Vector3& groundNormal, std::vector<Contact>& contacts) const
{
	// 半径の半分ずつに分けて進める（薄い壁のすり抜け防止）
	const float distance = motion.Magnitude();
	const float stepLength = Mathf::Max(radius_ * 0.5f, 0.01f);
	const int steps = static_cast<int>(Mathf::Clamp(std::ceil(distance / stepLength), 1.0f, static_cast<float>(MAX_SUBSTEPS)));
	const Vector3 delta = motion / static_cast<float>(steps);

	Vector3 position = start;
	for (int i = 0; i < steps; ++i)
	{
		position += delta;
		position = ResolvePenetration(position, flags, groundNormal, contacts);
	}
	return position;
}

Vector3 CharacterController::ResolvePenetration(const Vector3& position, unsigned int& flags, Vector3& groundNormal, std::vector<Contact>& contacts) const
{
	const float groundNormalMinY = std::cos(slopeLimit_ * Mathf::DEG2RAD);
	Vector3 result = position;

	for (int iteration = 0; iteration < MAX_RESOLVE_ITERATIONS; ++iteration)
	{
		bool isResolved = true;
		for (const Candidate& candidate : candidates_)
		{
			Vector3 start;
			Vector3 end;
			GetCapsule(result, start, end);

			Vector3 normal;
			Vector3 point;
			float depth = 0.0f;
			if (!Narrowphase::ComputePenetration(Narrowphase::MakeCapsule(start, end, radius_), candidate.shape, normal, depth, point)
				|| depth <= RESOLVE_EPSILON)
			{
				continue;
			}

			if (normal.y >= groundNormalMinY)
			{
				// 地面：真上にだけ押し出す（坂で横に滑らないように）
				result.y += depth / normal.y;
				flags |= CollisionFlags::BELOW;
				groundNormal = normal;
			}
			else if (normal.y <= CEILING_NORMAL_Y)
			{
				// 天井
				result += normal * depth;
				flags |= CollisionFlags::ABOVE;
			}
			else
			{
				// 壁：法線の向きに押し出す（壁沿いに滑る）
				result += normal * depth;
				flags |= CollisionFlags::SIDES;
			}

			contacts.push_back({ point, normal });
			isResolved = false;
		}
		if (isResolved)
		{
			break;
		}
	}
	return result;
}

bool CharacterController::SweepDown(const Vector3& start, float distance, Vector3& outPosition, Vector3& outNormal, Vector3& outPoint) const
{
	const int steps = std::max(1, static_cast<int>(std::ceil(distance / SWEEP_STEP)));
	float safeDistance = 0.0f;
	for (int i = 1; i <= steps; ++i)
	{
		float hitDistance = Mathf::Min(SWEEP_STEP * static_cast<float>(i), distance);
		if (!FindGroundOverlap(start + Vector3::DOWN * hitDistance, outNormal, outPoint))
		{
			safeDistance = hitDistance;
			continue;
		}

		// 触れ始めの位置を二分探索で詰める（触れ始めの法線が本当の面の向き）
		for (int j = 0; j < SWEEP_REFINE_ITERATIONS; ++j)
		{
			const float middle = (safeDistance + hitDistance) * 0.5f;
			Vector3 normal;
			Vector3 point;
			if (FindGroundOverlap(start + Vector3::DOWN * middle, normal, point))
			{
				hitDistance = middle;
				outNormal = normal;
				outPoint = point;
			}
			else
			{
				safeDistance = middle;
			}
		}
		outPosition = start + Vector3::DOWN * safeDistance;
		return true;
	}

	outPosition = start + Vector3::DOWN * distance;
	outNormal = Vector3::UP;
	outPoint = outPosition;
	return false;
}

bool CharacterController::FindGroundOverlap(const Vector3& position, Vector3& outNormal, Vector3& outPoint) const
{
	// 上向きの法線を持つ接触だけを見る（横の壁や天井に触れていても下ろせるように）
	constexpr float MIN_GROUND_NORMAL_Y = 0.01f;

	Vector3 start;
	Vector3 end;
	GetCapsule(position, start, end);
	const CollisionShape capsule = Narrowphase::MakeCapsule(start, end, radius_);

	bool isOverlapping = false;
	float deepest = RESOLVE_EPSILON;
	for (const Candidate& candidate : candidates_)
	{
		Vector3 normal;
		Vector3 point;
		float depth = 0.0f;
		if (Narrowphase::ComputePenetration(capsule, candidate.shape, normal, depth, point)
			&& normal.y > MIN_GROUND_NORMAL_Y && depth > deepest)
		{
			deepest = depth;
			outNormal = normal;
			outPoint = point;
			isOverlapping = true;
		}
	}
	return isOverlapping;
}

bool CharacterController::IsWalkableContact(const Vector3& normal, const Vector3& point, Vector3& outGroundNormal) const
{
	// normal と outGroundNormal が同じ変数でもよいように先に写す
	const Vector3 contactNormal = normal;
	const float groundNormalMinY = std::cos(slopeLimit_ * Mathf::DEG2RAD);
	if (contactNormal.y >= groundNormalMinY)
	{
		outGroundNormal = contactNormal;
		return true;
	}

	// 傾きが急でも、段差の角に乗っているなら地面とみなす：
	// 接触点の少し内側・少し上から真下にレイを飛ばし、歩ける面に当たるか調べる
	Vector3 inward(-contactNormal.x, 0.0f, -contactNormal.z);
	if (inward.SqrMagnitude() < 1.0e-8f)
	{
		return false;
	}
	inward = inward.Normalized();
	const Vector3 origin = point + inward * EDGE_PROBE_INSET + Vector3::UP * EDGE_PROBE_HEIGHT;
	const float maxDistance = EDGE_PROBE_HEIGHT * 2.0f;

	// 一番近い面で判定する（その下にある別の床で判定しないように）
	bool isHit = false;
	RaycastHit nearest;
	nearest.distance = maxDistance;
	for (const Candidate& candidate : candidates_)
	{
		float distance = 0.0f;
		Vector3 hitNormal;
		if (Narrowphase::Raycast(candidate.shape, origin, Vector3::DOWN, nearest.distance, distance, hitNormal))
		{
			nearest.distance = distance;
			nearest.normal = hitNormal;
			nearest.collider = candidate.collider;
			isHit = true;
		}
	}
	if (!isHit || nearest.normal.y < groundNormalMinY)
	{
		return false;
	}
	outGroundNormal = nearest.normal;
	return true;
}

void CharacterController::GatherCandidates(const Vector3& start, const Vector3& motion)
{
	// 動く前と後のカプセルを囲む箱を、段差の乗り越え（上）・地面への吸着（下）・押し出しの分だけ広げる
	Vector3 capsuleStart;
	Vector3 capsuleEnd;
	GetCapsule(start, capsuleStart, capsuleEnd);
	Bounds bounds(capsuleStart, capsuleStart);
	bounds.Encapsulate(capsuleEnd);
	bounds.Encapsulate(capsuleStart + motion);
	bounds.Encapsulate(capsuleEnd + motion);
	const float down = Mathf::Max(stepOffset_, MIN_SNAP_DISTANCE) + Mathf::Max(0.0f, -motion.y) + EDGE_PROBE_HEIGHT * 2.0f;
	bounds.Encapsulate(capsuleStart + motion + Vector3::DOWN * down);
	bounds.Encapsulate(capsuleEnd + Vector3::UP * stepOffset_);
	bounds = bounds.Expanded(radius_ * 2.0f);

	candidates_.clear();
	PhysicsWorld* world = GetWorld();
	if (world == nullptr)
	{
		return;
	}
	world->QueryBounds(bounds, queryBuffer_);
	const int layer = GetLayer();
	for (Collider* collider : queryBuffer_)
	{
		if (collider == this || collider->IsTrigger() || !CollisionLayer::CanCollide(layer, collider->GetLayer()))
		{
			continue;
		}
		candidates_.push_back({ collider, collider->GetWorldShape() });
	}
}
