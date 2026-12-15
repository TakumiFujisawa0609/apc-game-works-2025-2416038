#include "Engine/Physics/Narrowphase.h"

#include "Engine/Physics/Geometry.h"

namespace
{
	/// <summary>
	/// 球かカプセルか（球は長さ 0 のカプセルとして同じ計算で扱える）
	/// </summary>
	/// <param name="shape">形</param>
	/// <returns>球かカプセルなら true</returns>
	bool IsRound(const CollisionShape& shape)
	{
		return shape.type == SHAPE_TYPE::SPHERE || shape.type == SHAPE_TYPE::CAPSULE;
	}

	/// <summary>
	/// 球・カプセル a が b にめり込んでいるかを調べる
	/// </summary>
	/// <param name="a">球かカプセル</param>
	/// <param name="b">相手（どの形でもよい）</param>
	/// <param name="outNormal">a を押し出す向き</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点（b の表面上）</param>
	/// <returns>めり込んでいれば true</returns>
	bool RoundVsShape(const CollisionShape& a, const CollisionShape& b, Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		switch (b.type)
		{
		case SHAPE_TYPE::SPHERE:
			return Geometry::CapsuleVsSphere(a.start, a.end, a.radius, b.start, b.radius, outNormal, outDepth, outPoint);
		case SHAPE_TYPE::CAPSULE:
			return Geometry::CapsuleVsCapsule(a.start, a.end, a.radius, b.start, b.end, b.radius, outNormal, outDepth, outPoint);
		case SHAPE_TYPE::BOX:
			return Geometry::CapsuleVsBox(a.start, a.end, a.radius, b.start, b.rotation, b.halfExtents, outNormal, outDepth, outPoint);
		}
		return false;
	}
}

namespace Narrowphase
{
	CollisionShape MakeSphere(const Vector3& center, float radius)
	{
		CollisionShape shape;
		shape.type = SHAPE_TYPE::SPHERE;
		shape.start = center;
		shape.end = center;
		shape.radius = radius;
		return shape;
	}

	CollisionShape MakeCapsule(const Vector3& start, const Vector3& end, float radius)
	{
		CollisionShape shape;
		shape.type = SHAPE_TYPE::CAPSULE;
		shape.start = start;
		shape.end = end;
		shape.radius = radius;
		return shape;
	}

	CollisionShape MakeBox(const Vector3& center, const Quaternion& rotation, const Vector3& halfExtents)
	{
		CollisionShape shape;
		shape.type = SHAPE_TYPE::BOX;
		shape.start = center;
		shape.end = center;
		shape.rotation = rotation;
		shape.halfExtents = halfExtents;
		return shape;
	}

	Bounds ComputeBounds(const CollisionShape& shape)
	{
		if (IsRound(shape))
		{
			// 線分の両端を囲む箱を、半径だけ広げる
			Bounds bounds(shape.start, shape.start);
			bounds.Encapsulate(shape.end);
			return bounds.Expanded(shape.radius);
		}
		// 回転した箱は、回転後の 3 軸で広げる
		const Bounds local(-shape.halfExtents, shape.halfExtents);
		return local.Transformed(shape.rotation * Vector3::RIGHT, shape.rotation * Vector3::UP, shape.rotation * Vector3::FORWARD, shape.start);
	}

	bool ComputePenetration(const CollisionShape& a, const CollisionShape& b, Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		// 形の組み合わせごとに振り分ける（Box2D の衝突関数表と同じ考え方）
		if (IsRound(a))
		{
			return RoundVsShape(a, b, outNormal, outDepth, outPoint);
		}
		if (IsRound(b))
		{
			// 箱 vs 球・カプセル：逆向きに調べて向きを反転する
			Vector3 normal;
			float depth = 0.0f;
			Vector3 point;
			if (!RoundVsShape(b, a, normal, depth, point))
			{
				return false;
			}
			outNormal = -normal;
			outDepth = depth;
			outPoint = point - normal * depth;
			return true;
		}
		return Geometry::BoxVsBox(a.start, a.rotation, a.halfExtents, b.start, b.rotation, b.halfExtents, outNormal, outDepth, outPoint);
	}

	bool Overlaps(const CollisionShape& a, const CollisionShape& b)
	{
		Vector3 normal;
		float depth = 0.0f;
		Vector3 point;
		return ComputePenetration(a, b, normal, depth, point);
	}

	bool Raycast(const CollisionShape& shape, const Vector3& origin, const Vector3& direction, float maxDistance,
		float& outDistance, Vector3& outNormal)
	{
		bool isHit = false;
		switch (shape.type)
		{
		case SHAPE_TYPE::SPHERE:
			isHit = Geometry::RayVsSphere(origin, direction, shape.start, shape.radius, outDistance, outNormal);
			break;
		case SHAPE_TYPE::CAPSULE:
			isHit = Geometry::RayVsCapsule(origin, direction, shape.start, shape.end, shape.radius, outDistance, outNormal);
			break;
		case SHAPE_TYPE::BOX:
			isHit = Geometry::RayVsBox(origin, direction, shape.start, shape.rotation, shape.halfExtents, outDistance, outNormal);
			break;
		}
		return isHit && outDistance <= maxDistance;
	}
}
