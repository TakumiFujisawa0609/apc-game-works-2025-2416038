#include "Engine/Physics/Geometry.h"

#include <cmath>
#include "Engine/Math/Mathf.h"

namespace
{
	// 線分と箱の最近点を求めるときの繰り返し回数
	constexpr int SEGMENT_BOX_ITERATIONS = 6;

	// これより近ければ「中に入っている」とみなす距離
	constexpr float INSIDE_EPSILON = 1.0e-5f;

	/// <summary>
	/// 点を箱（原点中心・軸に平行）の中に収める
	/// </summary>
	/// <param name="point">点（箱のローカル座標）</param>
	/// <param name="halfExtents">箱の各軸の半分の大きさ</param>
	/// <returns>箱の中で一番近い点</returns>
	Vector3 ClampToBox(const Vector3& point, const Vector3& halfExtents)
	{
		return Vector3(
			Mathf::Clamp(point.x, -halfExtents.x, halfExtents.x),
			Mathf::Clamp(point.y, -halfExtents.y, halfExtents.y),
			Mathf::Clamp(point.z, -halfExtents.z, halfExtents.z));
	}

	/// <summary>
	/// 2 つの最近点からめり込みを求める（球どうしと同じ考え方）
	/// </summary>
	/// <param name="capsulePoint">カプセル側の最近点</param>
	/// <param name="capsuleRadius">カプセルの半径</param>
	/// <param name="otherPoint">相手側の最近点</param>
	/// <param name="otherRadius">相手の半径</param>
	/// <param name="outNormal">押し出す向き</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点</param>
	/// <returns>めり込んでいれば true</returns>
	bool SolveSpheres(const Vector3& capsulePoint, float capsuleRadius, const Vector3& otherPoint, float otherRadius,
		Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		const Vector3 difference = capsulePoint - otherPoint;
		const float distance = difference.Magnitude();
		const float radiusSum = capsuleRadius + otherRadius;
		if (distance >= radiusSum)
		{
			return false;
		}
		// 中心が完全に重なったときは上に押し出す
		outNormal = distance > INSIDE_EPSILON ? difference / distance : Vector3::UP;
		outDepth = radiusSum - distance;
		outPoint = otherPoint + outNormal * otherRadius;
		return true;
	}
}

namespace Geometry
{
	Vector3 ClosestPointOnSegment(const Vector3& point, const Vector3& segmentStart, const Vector3& segmentEnd)
	{
		const Vector3 segment = segmentEnd - segmentStart;
		const float lengthSquared = segment.SqrMagnitude();
		if (lengthSquared < 1.0e-12f)
		{
			return segmentStart;
		}
		const float t = Mathf::Clamp01(Vector3::Dot(point - segmentStart, segment) / lengthSquared);
		return segmentStart + segment * t;
	}

	void ClosestPointsBetweenSegments(const Vector3& start1, const Vector3& end1, const Vector3& start2, const Vector3& end2, Vector3& outClosest1, Vector3& outClosest2)
	{
		// Real-Time Collision Detection 5.1.9 の方法
		const Vector3 d1 = end1 - start1;
		const Vector3 d2 = end2 - start2;
		const Vector3 r = start1 - start2;
		const float a = Vector3::Dot(d1, d1);
		const float e = Vector3::Dot(d2, d2);
		const float f = Vector3::Dot(d2, r);
		constexpr float EPSILON = 1.0e-12f;

		float s = 0.0f;
		float t = 0.0f;
		if (a <= EPSILON && e <= EPSILON)
		{
			s = 0.0f;
			t = 0.0f;
		}
		else if (a <= EPSILON)
		{
			s = 0.0f;
			t = Mathf::Clamp01(f / e);
		}
		else
		{
			const float c = Vector3::Dot(d1, r);
			if (e <= EPSILON)
			{
				t = 0.0f;
				s = Mathf::Clamp01(-c / a);
			}
			else
			{
				const float b = Vector3::Dot(d1, d2);
				const float denominator = a * e - b * b;
				s = denominator > EPSILON ? Mathf::Clamp01((b * f - c * e) / denominator) : 0.0f;
				t = (b * s + f) / e;
				if (t < 0.0f)
				{
					t = 0.0f;
					s = Mathf::Clamp01(-c / a);
				}
				else if (t > 1.0f)
				{
					t = 1.0f;
					s = Mathf::Clamp01((b - c) / a);
				}
			}
		}
		outClosest1 = start1 + d1 * s;
		outClosest2 = start2 + d2 * t;
	}

	bool CapsuleVsSphere(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& sphereCenter, float sphereRadius,
		Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		const Vector3 closest = ClosestPointOnSegment(sphereCenter, capsuleStart, capsuleEnd);
		return SolveSpheres(closest, capsuleRadius, sphereCenter, sphereRadius, outNormal, outDepth, outPoint);
	}

	bool CapsuleVsCapsule(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& otherStart, const Vector3& otherEnd, float otherRadius,
		Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		Vector3 closest1;
		Vector3 closest2;
		ClosestPointsBetweenSegments(capsuleStart, capsuleEnd, otherStart, otherEnd, closest1, closest2);
		return SolveSpheres(closest1, capsuleRadius, closest2, otherRadius, outNormal, outDepth, outPoint);
	}

	bool CapsuleVsBox(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& boxCenter, const Quaternion& boxRotation, const Vector3& boxHalfExtents,
		Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		// 箱のローカル座標で考える（箱が原点にあって軸に平行）
		const Quaternion inverse = Quaternion::Inverse(boxRotation);
		const Vector3 localStart = inverse * (capsuleStart - boxCenter);
		const Vector3 localEnd = inverse * (capsuleEnd - boxCenter);

		// 線分と箱の最近点：「箱に収める」と「線分に戻す」を交互に繰り返す（凸どうしなので収束する）
		Vector3 segmentPoint = ClosestPointOnSegment(Vector3::ZERO, localStart, localEnd);
		Vector3 boxPoint = ClampToBox(segmentPoint, boxHalfExtents);
		for (int i = 0; i < SEGMENT_BOX_ITERATIONS; ++i)
		{
			segmentPoint = ClosestPointOnSegment(boxPoint, localStart, localEnd);
			boxPoint = ClampToBox(segmentPoint, boxHalfExtents);
		}

		const Vector3 difference = segmentPoint - boxPoint;
		const float distance = difference.Magnitude();
		if (distance >= capsuleRadius)
		{
			return false;
		}

		Vector3 localNormal;
		Vector3 localPoint;
		if (distance > INSIDE_EPSILON)
		{
			// 線分が箱の外：最近点どうしを結ぶ向きに押し出す
			localNormal = difference / distance;
			localPoint = boxPoint;
			outDepth = capsuleRadius - distance;
		}
		else
		{
			// 線分が箱の中：一番浅い面から押し出す
			const float penetrationX = boxHalfExtents.x - Mathf::Abs(segmentPoint.x);
			const float penetrationY = boxHalfExtents.y - Mathf::Abs(segmentPoint.y);
			const float penetrationZ = boxHalfExtents.z - Mathf::Abs(segmentPoint.z);
			localPoint = segmentPoint;
			if (penetrationY <= penetrationX && penetrationY <= penetrationZ)
			{
				localNormal = Vector3(0.0f, Mathf::Sign(segmentPoint.y), 0.0f);
				localPoint.y = localNormal.y * boxHalfExtents.y;
				outDepth = penetrationY + capsuleRadius;
			}
			else if (penetrationX <= penetrationZ)
			{
				localNormal = Vector3(Mathf::Sign(segmentPoint.x), 0.0f, 0.0f);
				localPoint.x = localNormal.x * boxHalfExtents.x;
				outDepth = penetrationX + capsuleRadius;
			}
			else
			{
				localNormal = Vector3(0.0f, 0.0f, Mathf::Sign(segmentPoint.z));
				localPoint.z = localNormal.z * boxHalfExtents.z;
				outDepth = penetrationZ + capsuleRadius;
			}
		}

		outNormal = boxRotation * localNormal;
		outPoint = boxCenter + boxRotation * localPoint;
		return true;
	}

	bool RayVsSphere(const Vector3& origin, const Vector3& direction, const Vector3& center, float radius,
		float& outDistance, Vector3& outNormal)
	{
		const Vector3 m = origin - center;
		const float b = Vector3::Dot(m, direction);
		const float c = Vector3::Dot(m, m) - radius * radius;
		if (c > 0.0f && b > 0.0f)
		{
			return false;
		}
		const float discriminant = b * b - c;
		if (discriminant < 0.0f)
		{
			return false;
		}
		const float t = -b - std::sqrt(discriminant);
		if (t < 0.0f)
		{
			return false;
		}
		outDistance = t;
		outNormal = (origin + direction * t - center).Normalized();
		return true;
	}

	bool RayVsCapsule(const Vector3& origin, const Vector3& direction, const Vector3& capsuleStart, const Vector3& capsuleEnd, float radius,
		float& outDistance, Vector3& outNormal)
	{
		// 円柱部分と両端の球をそれぞれ調べて近いほうを使う
		bool isHit = false;
		float bestDistance = Mathf::INFINITY_VALUE;

		const Vector3 axis = capsuleEnd - capsuleStart;
		const float axisLengthSquared = axis.SqrMagnitude();
		if (axisLengthSquared > 1.0e-12f)
		{
			const Vector3 oa = origin - capsuleStart;
			const float axisDotDirection = Vector3::Dot(axis, direction);
			const float axisDotOa = Vector3::Dot(axis, oa);
			const float a = axisLengthSquared - axisDotDirection * axisDotDirection;
			const float b = axisLengthSquared * Vector3::Dot(oa, direction) - axisDotOa * axisDotDirection;
			const float c = axisLengthSquared * Vector3::Dot(oa, oa) - axisDotOa * axisDotOa - radius * radius * axisLengthSquared;
			const float discriminant = b * b - a * c;
			if (a > 1.0e-8f && discriminant >= 0.0f)
			{
				const float t = (-b - std::sqrt(discriminant)) / a;
				const float height = axisDotOa + t * axisDotDirection;
				if (t >= 0.0f && height > 0.0f && height < axisLengthSquared)
				{
					isHit = true;
					bestDistance = t;
				}
			}
		}

		float sphereDistance = 0.0f;
		Vector3 sphereNormal;
		if (RayVsSphere(origin, direction, capsuleStart, radius, sphereDistance, sphereNormal) && sphereDistance < bestDistance)
		{
			isHit = true;
			bestDistance = sphereDistance;
		}
		if (RayVsSphere(origin, direction, capsuleEnd, radius, sphereDistance, sphereNormal) && sphereDistance < bestDistance)
		{
			isHit = true;
			bestDistance = sphereDistance;
		}

		if (!isHit)
		{
			return false;
		}
		const Vector3 point = origin + direction * bestDistance;
		outDistance = bestDistance;
		outNormal = (point - ClosestPointOnSegment(point, capsuleStart, capsuleEnd)).Normalized();
		return true;
	}

	bool RayVsBox(const Vector3& origin, const Vector3& direction, const Vector3& boxCenter, const Quaternion& boxRotation, const Vector3& boxHalfExtents,
		float& outDistance, Vector3& outNormal)
	{
		const Quaternion inverse = Quaternion::Inverse(boxRotation);
		const Vector3 localOrigin = inverse * (origin - boxCenter);
		const Vector3 localDirection = inverse * direction;

		const float originAxes[3] = { localOrigin.x, localOrigin.y, localOrigin.z };
		const float directionAxes[3] = { localDirection.x, localDirection.y, localDirection.z };
		const float halfAxes[3] = { boxHalfExtents.x, boxHalfExtents.y, boxHalfExtents.z };

		// スラブ法：各軸の「入る距離」の最大と「出る距離」の最小を比べる
		float enter = -Mathf::INFINITY_VALUE;
		float exit = Mathf::INFINITY_VALUE;
		int enterAxis = -1;
		float enterSign = 0.0f;
		for (int axis = 0; axis < 3; ++axis)
		{
			if (Mathf::Abs(directionAxes[axis]) < 1.0e-8f)
			{
				if (Mathf::Abs(originAxes[axis]) > halfAxes[axis])
				{
					return false;
				}
				continue;
			}
			float t1 = (-halfAxes[axis] - originAxes[axis]) / directionAxes[axis];
			float t2 = (halfAxes[axis] - originAxes[axis]) / directionAxes[axis];
			if (t1 > t2)
			{
				const float temp = t1;
				t1 = t2;
				t2 = temp;
			}
			if (t1 > enter)
			{
				enter = t1;
				enterAxis = axis;
				enterSign = -Mathf::Sign(directionAxes[axis]);
			}
			exit = Mathf::Min(exit, t2);
			if (enter > exit)
			{
				return false;
			}
		}

		if (enterAxis < 0 || enter < 0.0f)
		{
			return false;
		}

		Vector3 localNormal;
		if (enterAxis == 0) { localNormal = Vector3(enterSign, 0.0f, 0.0f); }
		if (enterAxis == 1) { localNormal = Vector3(0.0f, enterSign, 0.0f); }
		if (enterAxis == 2) { localNormal = Vector3(0.0f, 0.0f, enterSign); }

		outDistance = enter;
		outNormal = boxRotation * localNormal;
		return true;
	}
}

namespace Geometry
{
	bool BoxVsBox(const Vector3& centerA, const Quaternion& rotationA, const Vector3& halfExtentsA,
		const Vector3& centerB, const Quaternion& rotationB, const Vector3& halfExtentsB,
		Vector3& outNormal, float& outDepth, Vector3& outPoint)
	{
		const Vector3 axesA[3] = { rotationA * Vector3::RIGHT, rotationA * Vector3::UP, rotationA * Vector3::FORWARD };
		const Vector3 axesB[3] = { rotationB * Vector3::RIGHT, rotationB * Vector3::UP, rotationB * Vector3::FORWARD };
		const float halfA[3] = { halfExtentsA.x, halfExtentsA.y, halfExtentsA.z };
		const float halfB[3] = { halfExtentsB.x, halfExtentsB.y, halfExtentsB.z };
		const Vector3 offset = centerA - centerB;

		// 調べる軸：A の 3 軸、B の 3 軸、A と B の軸の外積 9 本
		Vector3 axes[15];
		int axisCount = 0;
		for (int i = 0; i < 3; ++i)
		{
			axes[axisCount++] = axesA[i];
			axes[axisCount++] = axesB[i];
		}
		for (int i = 0; i < 3; ++i)
		{
			for (int j = 0; j < 3; ++j)
			{
				const Vector3 cross = Vector3::Cross(axesA[i], axesB[j]);
				if (cross.SqrMagnitude() > 1.0e-6f)
				{
					// 平行な軸どうしの外積は 0 になり、軸として使えない（面の軸で足りる）
					axes[axisCount++] = cross.Normalized();
				}
			}
		}

		// 各軸に箱を投影した区間が重なる量を調べ、一番小さい軸で押し出す
		float minOverlap = Mathf::INFINITY_VALUE;
		Vector3 bestAxis = Vector3::UP;
		for (int i = 0; i < axisCount; ++i)
		{
			const Vector3& axis = axes[i];
			float radiusA = 0.0f;
			float radiusB = 0.0f;
			for (int k = 0; k < 3; ++k)
			{
				radiusA += halfA[k] * Mathf::Abs(Vector3::Dot(axesA[k], axis));
				radiusB += halfB[k] * Mathf::Abs(Vector3::Dot(axesB[k], axis));
			}
			const float distance = Vector3::Dot(offset, axis);
			const float overlap = radiusA + radiusB - Mathf::Abs(distance);
			if (overlap < 0.0f)
			{
				return false;
			}
			if (overlap < minOverlap)
			{
				minOverlap = overlap;
				bestAxis = distance >= 0.0f ? axis : -axis;
			}
		}

		outNormal = bestAxis;
		outDepth = minOverlap;
		const Vector3 localA = Quaternion::Inverse(rotationB) * offset;
		outPoint = centerB + rotationB * ClampToBox(localA, halfExtentsB);
		return true;
	}
}
