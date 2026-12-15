#include "Engine/Math/Vector3.h"

#include <cmath>
#include <DxLib.h>
#include "Engine/Math/Mathf.h"

const Vector3 Vector3::ZERO = Vector3(0.0f, 0.0f, 0.0f);
const Vector3 Vector3::ONE = Vector3(1.0f, 1.0f, 1.0f);
const Vector3 Vector3::UP = Vector3(0.0f, 1.0f, 0.0f);
const Vector3 Vector3::DOWN = Vector3(0.0f, -1.0f, 0.0f);
const Vector3 Vector3::RIGHT = Vector3(1.0f, 0.0f, 0.0f);
const Vector3 Vector3::LEFT = Vector3(-1.0f, 0.0f, 0.0f);
const Vector3 Vector3::FORWARD = Vector3(0.0f, 0.0f, 1.0f);
const Vector3 Vector3::BACK = Vector3(0.0f, 0.0f, -1.0f);

Vector3::Vector3()
{
}

Vector3::Vector3(float x, float y, float z)
	: x(x), y(y), z(z)
{
}

float Vector3::Magnitude() const
{
	return std::sqrt(x * x + y * y + z * z);
}

float Vector3::SqrMagnitude() const
{
	return x * x + y * y + z * z;
}

Vector3 Vector3::Normalized() const
{
	const float length = Magnitude();
	if (length < 1.0e-6f)
	{
		return ZERO;
	}
	return Vector3(x / length, y / length, z / length);
}

void Vector3::Normalize()
{
	*this = Normalized();
}

DxLib::tagVECTOR Vector3::ToDxVector() const
{
	return VGet(x, y, z);
}

Vector3 Vector3::FromDxVector(const DxLib::tagVECTOR& vector)
{
	return Vector3(vector.x, vector.y, vector.z);
}

float Vector3::Dot(const Vector3& a, const Vector3& b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 Vector3::Cross(const Vector3& a, const Vector3& b)
{
	return Vector3(
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x);
}

float Vector3::Distance(const Vector3& a, const Vector3& b)
{
	return (a - b).Magnitude();
}

Vector3 Vector3::Scale(const Vector3& a, const Vector3& b)
{
	return Vector3(a.x * b.x, a.y * b.y, a.z * b.z);
}

Vector3 Vector3::Lerp(const Vector3& a, const Vector3& b, float t)
{
	t = Mathf::Clamp01(t);
	return a + (b - a) * t;
}

Vector3 Vector3::MoveTowards(const Vector3& current, const Vector3& target, float maxDistanceDelta)
{
	const Vector3 delta = target - current;
	const float distance = delta.Magnitude();
	if (distance <= maxDistanceDelta || distance < 1.0e-6f)
	{
		return target;
	}
	return current + delta / distance * maxDistanceDelta;
}

Vector3 Vector3::ClampMagnitude(const Vector3& vector, float maxLength)
{
	if (vector.SqrMagnitude() > maxLength * maxLength)
	{
		return vector.Normalized() * maxLength;
	}
	return vector;
}

Vector3 Vector3::ProjectOnPlane(const Vector3& vector, const Vector3& planeNormal)
{
	return vector - planeNormal * Dot(vector, planeNormal);
}

float Vector3::Angle(const Vector3& from, const Vector3& to)
{
	const float denominator = std::sqrt(from.SqrMagnitude() * to.SqrMagnitude());
	if (denominator < 1.0e-12f)
	{
		return 0.0f;
	}
	const float cosine = Mathf::Clamp(Dot(from, to) / denominator, -1.0f, 1.0f);
	return std::acos(cosine) * Mathf::RAD2DEG;
}

Vector3 Vector3::SmoothDamp(const Vector3& current, const Vector3& target, Vector3& currentVelocity, float smoothTime, float deltaTime)
{
	// Unity と同じ近似式（臨界減衰のバネ）
	smoothTime = Mathf::Max(0.0001f, smoothTime);
	const float omega = 2.0f / smoothTime;
	const float x = omega * deltaTime;
	const float exp = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
	const Vector3 change = current - target;
	const Vector3 temp = (currentVelocity + change * omega) * deltaTime;
	currentVelocity = (currentVelocity - temp * omega) * exp;
	Vector3 output = target + (change + temp) * exp;

	// 行き過ぎ防止
	if (Dot(target - current, output - target) > 0.0f)
	{
		output = target;
		currentVelocity = ZERO;
	}
	return output;
}

Vector3 Vector3::operator+(const Vector3& other) const
{
	return Vector3(x + other.x, y + other.y, z + other.z);
}

Vector3 Vector3::operator-(const Vector3& other) const
{
	return Vector3(x - other.x, y - other.y, z - other.z);
}

Vector3 Vector3::operator-() const
{
	return Vector3(-x, -y, -z);
}

Vector3 Vector3::operator*(float scalar) const
{
	return Vector3(x * scalar, y * scalar, z * scalar);
}

Vector3 Vector3::operator/(float scalar) const
{
	return Vector3(x / scalar, y / scalar, z / scalar);
}

Vector3& Vector3::operator+=(const Vector3& other)
{
	x += other.x;
	y += other.y;
	z += other.z;
	return *this;
}

Vector3& Vector3::operator-=(const Vector3& other)
{
	x -= other.x;
	y -= other.y;
	z -= other.z;
	return *this;
}

Vector3& Vector3::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	z *= scalar;
	return *this;
}

Vector3& Vector3::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	z /= scalar;
	return *this;
}

bool Vector3::operator==(const Vector3& other) const
{
	return (*this - other).SqrMagnitude() < 1.0e-10f;
}

bool Vector3::operator!=(const Vector3& other) const
{
	return !(*this == other);
}

Vector3 operator*(float scalar, const Vector3& vector)
{
	return vector * scalar;
}
