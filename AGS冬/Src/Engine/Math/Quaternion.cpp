#include "Engine/Math/Quaternion.h"

#include <cmath>
#include "Engine/Math/Mathf.h"

const Quaternion Quaternion::IDENTITY = Quaternion(0.0f, 0.0f, 0.0f, 1.0f);

Quaternion::Quaternion()
{
}

Quaternion::Quaternion(float x, float y, float z, float w)
	: x(x), y(y), z(z), w(w)
{
}

Quaternion Quaternion::Euler(float x, float y, float z)
{
	// Unity と同じく Z → X → Y の順に回す（q = qy * qx * qz）
	const Quaternion qx = AngleAxis(x, Vector3::RIGHT);
	const Quaternion qy = AngleAxis(y, Vector3::UP);
	const Quaternion qz = AngleAxis(z, Vector3::FORWARD);
	return qy * qx * qz;
}

Quaternion Quaternion::Euler(const Vector3& euler)
{
	return Euler(euler.x, euler.y, euler.z);
}

Quaternion Quaternion::AngleAxis(float angle, const Vector3& axis)
{
	const Vector3 normalizedAxis = axis.Normalized();
	if (normalizedAxis.SqrMagnitude() < 1.0e-12f)
	{
		return IDENTITY;
	}
	const float halfAngle = angle * Mathf::DEG2RAD * 0.5f;
	const float sine = std::sin(halfAngle);
	return Quaternion(normalizedAxis.x * sine, normalizedAxis.y * sine, normalizedAxis.z * sine, std::cos(halfAngle));
}

Quaternion Quaternion::LookRotation(const Vector3& forward, const Vector3& up)
{
	Vector3 zAxis = forward.Normalized();
	if (zAxis.SqrMagnitude() < 1.0e-12f)
	{
		return IDENTITY;
	}
	Vector3 xAxis = Vector3::Cross(up, zAxis).Normalized();
	if (xAxis.SqrMagnitude() < 1.0e-12f)
	{
		// forward と up が平行なときは適当な横方向を使う
		xAxis = Vector3::Cross(Vector3::FORWARD, zAxis).Normalized();
		if (xAxis.SqrMagnitude() < 1.0e-12f)
		{
			xAxis = Vector3::RIGHT;
		}
	}
	const Vector3 yAxis = Vector3::Cross(zAxis, xAxis);

	// 回転行列（列が各軸）からクォータニオンへ
	const float m00 = xAxis.x, m01 = yAxis.x, m02 = zAxis.x;
	const float m10 = xAxis.y, m11 = yAxis.y, m12 = zAxis.y;
	const float m20 = xAxis.z, m21 = yAxis.z, m22 = zAxis.z;
	const float trace = m00 + m11 + m22;

	Quaternion result;
	if (trace > 0.0f)
	{
		const float s = std::sqrt(trace + 1.0f) * 2.0f;
		result.w = 0.25f * s;
		result.x = (m21 - m12) / s;
		result.y = (m02 - m20) / s;
		result.z = (m10 - m01) / s;
	}
	else if (m00 > m11 && m00 > m22)
	{
		const float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
		result.w = (m21 - m12) / s;
		result.x = 0.25f * s;
		result.y = (m01 + m10) / s;
		result.z = (m02 + m20) / s;
	}
	else if (m11 > m22)
	{
		const float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
		result.w = (m02 - m20) / s;
		result.x = (m01 + m10) / s;
		result.y = 0.25f * s;
		result.z = (m12 + m21) / s;
	}
	else
	{
		const float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
		result.w = (m10 - m01) / s;
		result.x = (m02 + m20) / s;
		result.y = (m12 + m21) / s;
		result.z = 0.25f * s;
	}
	return result.Normalized();
}

Quaternion Quaternion::Slerp(const Quaternion& a, const Quaternion& b, float t)
{
	t = Mathf::Clamp01(t);
	Quaternion end = b;
	float cosine = Dot(a, b);

	// 遠回りしないように向きをそろえる
	if (cosine < 0.0f)
	{
		end = Quaternion(-b.x, -b.y, -b.z, -b.w);
		cosine = -cosine;
	}

	float wa = 1.0f - t;
	float wb = t;
	if (cosine < 0.9995f)
	{
		const float angle = std::acos(cosine);
		const float sine = std::sin(angle);
		wa = std::sin((1.0f - t) * angle) / sine;
		wb = std::sin(t * angle) / sine;
	}
	return Quaternion(
		a.x * wa + end.x * wb,
		a.y * wa + end.y * wb,
		a.z * wa + end.z * wb,
		a.w * wa + end.w * wb).Normalized();
}

Quaternion Quaternion::RotateTowards(const Quaternion& from, const Quaternion& to, float maxDegreesDelta)
{
	const float angle = Angle(from, to);
	if (angle < 1.0e-4f)
	{
		return to;
	}
	return Slerp(from, to, Mathf::Min(1.0f, maxDegreesDelta / angle));
}

float Quaternion::Angle(const Quaternion& a, const Quaternion& b)
{
	const float dot = Mathf::Min(Mathf::Abs(Dot(a, b)), 1.0f);
	return std::acos(dot) * 2.0f * Mathf::RAD2DEG;
}

float Quaternion::Dot(const Quaternion& a, const Quaternion& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

Quaternion Quaternion::Inverse(const Quaternion& rotation)
{
	// 長さ 1 を前提に共役を返す
	return Quaternion(-rotation.x, -rotation.y, -rotation.z, rotation.w);
}

Quaternion Quaternion::Normalized() const
{
	const float length = std::sqrt(x * x + y * y + z * z + w * w);
	if (length < 1.0e-12f)
	{
		return IDENTITY;
	}
	return Quaternion(x / length, y / length, z / length, w / length);
}

Vector3 Quaternion::GetEulerAngles() const
{
	// q = qy * qx * qz の分解
	const float sinX = Mathf::Clamp(2.0f * (w * x - y * z), -1.0f, 1.0f);
	float eulerX = std::asin(sinX);
	float eulerY = 0.0f;
	float eulerZ = 0.0f;

	if (Mathf::Abs(sinX) < 0.9999f)
	{
		eulerY = std::atan2(2.0f * (x * z + w * y), 1.0f - 2.0f * (x * x + y * y));
		eulerZ = std::atan2(2.0f * (x * y + w * z), 1.0f - 2.0f * (x * x + z * z));
	}
	else
	{
		// ジンバルロック：ロールを 0 にしてヨーにまとめる
		eulerY = std::atan2(-2.0f * (x * z - w * y), 1.0f - 2.0f * (y * y + z * z));
	}

	return Vector3(
		Mathf::Repeat(eulerX * Mathf::RAD2DEG, 360.0f),
		Mathf::Repeat(eulerY * Mathf::RAD2DEG, 360.0f),
		Mathf::Repeat(eulerZ * Mathf::RAD2DEG, 360.0f));
}

Quaternion Quaternion::operator*(const Quaternion& other) const
{
	return Quaternion(
		w * other.x + x * other.w + y * other.z - z * other.y,
		w * other.y - x * other.z + y * other.w + z * other.x,
		w * other.z + x * other.y - y * other.x + z * other.w,
		w * other.w - x * other.x - y * other.y - z * other.z);
}

Vector3 Quaternion::operator*(const Vector3& vector) const
{
	// v' = v + 2w(q×v) + 2q×(q×v)
	const Vector3 q(x, y, z);
	const Vector3 t = Vector3::Cross(q, vector) * 2.0f;
	return vector + t * w + Vector3::Cross(q, t);
}
