#include "Engine/Math/Bounds.h"

#include "Engine/Math/Mathf.h"

namespace
{
	/// <summary>
	/// 成分ごとの小さいほう
	/// </summary>
	/// <param name="a">ベクトル 1</param>
	/// <param name="b">ベクトル 2</param>
	/// <returns>成分ごとの小さいほう</returns>
	Vector3 MinPerAxis(const Vector3& a, const Vector3& b)
	{
		return Vector3(Mathf::Min(a.x, b.x), Mathf::Min(a.y, b.y), Mathf::Min(a.z, b.z));
	}

	/// <summary>
	/// 成分ごとの大きいほう
	/// </summary>
	/// <param name="a">ベクトル 1</param>
	/// <param name="b">ベクトル 2</param>
	/// <returns>成分ごとの大きいほう</returns>
	Vector3 MaxPerAxis(const Vector3& a, const Vector3& b)
	{
		return Vector3(Mathf::Max(a.x, b.x), Mathf::Max(a.y, b.y), Mathf::Max(a.z, b.z));
	}

	/// <summary>
	/// 成分ごとの絶対値
	/// </summary>
	/// <param name="v">ベクトル</param>
	/// <returns>成分ごとの絶対値</returns>
	Vector3 AbsPerAxis(const Vector3& v)
	{
		return Vector3(Mathf::Abs(v.x), Mathf::Abs(v.y), Mathf::Abs(v.z));
	}
}

Bounds::Bounds()
	: min_(Mathf::INFINITY_VALUE, Mathf::INFINITY_VALUE, Mathf::INFINITY_VALUE)
	, max_(-Mathf::INFINITY_VALUE, -Mathf::INFINITY_VALUE, -Mathf::INFINITY_VALUE)
{
}

Bounds::Bounds(const Vector3& min, const Vector3& max)
	: min_(min)
	, max_(max)
{
}

Bounds Bounds::FromCenterExtents(const Vector3& center, const Vector3& extents)
{
	const Vector3 absExtents = AbsPerAxis(extents);
	return Bounds(center - absExtents, center + absExtents);
}

Bounds Bounds::Union(const Bounds& a, const Bounds& b)
{
	return Bounds(MinPerAxis(a.min_, b.min_), MaxPerAxis(a.max_, b.max_));
}

const Vector3& Bounds::GetMin() const
{
	return min_;
}

const Vector3& Bounds::GetMax() const
{
	return max_;
}

Vector3 Bounds::GetCenter() const
{
	return (min_ + max_) * 0.5f;
}

Vector3 Bounds::GetExtents() const
{
	return (max_ - min_) * 0.5f;
}

Vector3 Bounds::GetSize() const
{
	return max_ - min_;
}

bool Bounds::IsValid() const
{
	return min_.x <= max_.x && min_.y <= max_.y && min_.z <= max_.z;
}

void Bounds::Encapsulate(const Vector3& point)
{
	min_ = MinPerAxis(min_, point);
	max_ = MaxPerAxis(max_, point);
}

void Bounds::Encapsulate(const Bounds& bounds)
{
	min_ = MinPerAxis(min_, bounds.min_);
	max_ = MaxPerAxis(max_, bounds.max_);
}

Bounds Bounds::Expanded(float amount) const
{
	const Vector3 margin(amount, amount, amount);
	return Bounds(min_ - margin, max_ + margin);
}

bool Bounds::Intersects(const Bounds& other) const
{
	// どれか 1 軸でも離れていれば重ならない（分離軸）
	return min_.x <= other.max_.x && max_.x >= other.min_.x
		&& min_.y <= other.max_.y && max_.y >= other.min_.y
		&& min_.z <= other.max_.z && max_.z >= other.min_.z;
}

bool Bounds::Contains(const Bounds& other) const
{
	return min_.x <= other.min_.x && min_.y <= other.min_.y && min_.z <= other.min_.z
		&& other.max_.x <= max_.x && other.max_.y <= max_.y && other.max_.z <= max_.z;
}

float Bounds::GetSurfaceArea() const
{
	const Vector3 size = GetSize();
	return 2.0f * (size.x * size.y + size.y * size.z + size.z * size.x);
}

bool Bounds::IntersectRay(const Vector3& origin, const Vector3& direction, float maxDistance, float& outDistance) const
{
	// 各軸の「板 2 枚の間」に入っている区間を求め、3 軸の共通部分が残れば当たり
	float enter = 0.0f;
	float exit = maxDistance;
	const float origins[3] = { origin.x, origin.y, origin.z };
	const float directions[3] = { direction.x, direction.y, direction.z };
	const float mins[3] = { min_.x, min_.y, min_.z };
	const float maxs[3] = { max_.x, max_.y, max_.z };
	for (int axis = 0; axis < 3; ++axis)
	{
		if (Mathf::Abs(directions[axis]) < 1.0e-8f)
		{
			// 軸と平行：板の間に始点が無ければ当たらない
			if (origins[axis] < mins[axis] || origins[axis] > maxs[axis])
			{
				return false;
			}
			continue;
		}
		const float inverse = 1.0f / directions[axis];
		float entry = (mins[axis] - origins[axis]) * inverse;
		float leave = (maxs[axis] - origins[axis]) * inverse;
		if (entry > leave)
		{
			const float temp = entry;
			entry = leave;
			leave = temp;
		}
		enter = Mathf::Max(enter, entry);
		exit = Mathf::Min(exit, leave);
		if (enter > exit)
		{
			return false;
		}
	}
	outDistance = enter;
	return true;
}

Bounds Bounds::Transformed(const Vector3& axisX, const Vector3& axisY, const Vector3& axisZ, const Vector3& position) const
{
	// 中心は普通に動かし、半分の大きさは「軸の絶対値」で広げる（Arvo の方法）。8 つの角を全部動かすより速い
	const Vector3 center = GetCenter();
	const Vector3 extents = GetExtents();
	const Vector3 newCenter = position + axisX * center.x + axisY * center.y + axisZ * center.z;
	const Vector3 newExtents = AbsPerAxis(axisX) * extents.x + AbsPerAxis(axisY) * extents.y + AbsPerAxis(axisZ) * extents.z;
	return Bounds(newCenter - newExtents, newCenter + newExtents);
}
