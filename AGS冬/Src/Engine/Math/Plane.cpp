#include "Engine/Math/Plane.h"

#include <cmath>

Plane::Plane()
{
}

Plane::Plane(float a, float b, float c, float d)
{
	const float length = std::sqrt(a * a + b * b + c * c);
	const float inverse = length > 0.0f ? 1.0f / length : 0.0f;
	normal_ = Vector3(a * inverse, b * inverse, c * inverse);
	distance_ = d * inverse;
}

const Vector3& Plane::GetNormal() const
{
	return normal_;
}

float Plane::GetDistance() const
{
	return distance_;
}

float Plane::GetDistanceToPoint(const Vector3& point) const
{
	return Vector3::Dot(normal_, point) + distance_;
}
