#include "Engine/Math/Vector2.h"

#include <cmath>

const Vector2 Vector2::ZERO = Vector2(0.0f, 0.0f);
const Vector2 Vector2::ONE = Vector2(1.0f, 1.0f);

Vector2::Vector2()
{
}

Vector2::Vector2(float x, float y)
	: x(x), y(y)
{
}

float Vector2::Magnitude() const
{
	return std::sqrt(x * x + y * y);
}

float Vector2::SqrMagnitude() const
{
	return x * x + y * y;
}

Vector2 Vector2::Normalized() const
{
	const float length = Magnitude();
	if (length < 1.0e-6f)
	{
		return ZERO;
	}
	return Vector2(x / length, y / length);
}

Vector2 Vector2::ClampMagnitude(const Vector2& vector, float maxLength)
{
	const float sqrLength = vector.SqrMagnitude();
	if (sqrLength > maxLength * maxLength)
	{
		return vector.Normalized() * maxLength;
	}
	return vector;
}

Vector2 Vector2::operator+(const Vector2& other) const
{
	return Vector2(x + other.x, y + other.y);
}

Vector2 Vector2::operator-(const Vector2& other) const
{
	return Vector2(x - other.x, y - other.y);
}

Vector2 Vector2::operator*(float scalar) const
{
	return Vector2(x * scalar, y * scalar);
}

Vector2 Vector2::operator/(float scalar) const
{
	return Vector2(x / scalar, y / scalar);
}

Vector2& Vector2::operator+=(const Vector2& other)
{
	x += other.x;
	y += other.y;
	return *this;
}

Vector2& Vector2::operator-=(const Vector2& other)
{
	x -= other.x;
	y -= other.y;
	return *this;
}
