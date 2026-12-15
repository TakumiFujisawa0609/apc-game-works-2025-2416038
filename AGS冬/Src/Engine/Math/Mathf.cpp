#include "Engine/Math/Mathf.h"

#include <cmath>

namespace Mathf
{
	float Clamp(float value, float min, float max)
	{
		if (value < min) { return min; }
		if (value > max) { return max; }
		return value;
	}

	float Clamp01(float value)
	{
		return Clamp(value, 0.0f, 1.0f);
	}

	float Min(float a, float b)
	{
		return a < b ? a : b;
	}

	float Max(float a, float b)
	{
		return a > b ? a : b;
	}

	float Abs(float value)
	{
		return std::fabs(value);
	}

	float Sign(float value)
	{
		return value >= 0.0f ? 1.0f : -1.0f;
	}

	float Lerp(float a, float b, float t)
	{
		return a + (b - a) * Clamp01(t);
	}

	float MoveTowards(float current, float target, float maxDelta)
	{
		if (Abs(target - current) <= maxDelta)
		{
			return target;
		}
		return current + Sign(target - current) * maxDelta;
	}

	float DeltaAngle(float current, float target)
	{
		float delta = Repeat(target - current, 360.0f);
		if (delta > 180.0f)
		{
			delta -= 360.0f;
		}
		return delta;
	}

	float Repeat(float t, float length)
	{
		return Clamp(t - std::floor(t / length) * length, 0.0f, length);
	}

	bool Approximately(float a, float b)
	{
		return Abs(b - a) < Max(1.0e-6f * Max(Abs(a), Abs(b)), EPSILON * 8.0f);
	}

	float SmoothDamp(float current, float target, float& currentVelocity, float smoothTime, float deltaTime)
	{
		// Unity と同じ近似式（臨界減衰のバネ）
		smoothTime = Max(0.0001f, smoothTime);
		const float omega = 2.0f / smoothTime;
		const float x = omega * deltaTime;
		const float exp = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
		const float change = current - target;
		const float originalTarget = target;
		const float temp = (currentVelocity + omega * change) * deltaTime;
		currentVelocity = (currentVelocity - omega * temp) * exp;
		float output = (current - change) + (change + temp) * exp;

		// 行き過ぎ防止
		if ((originalTarget - current > 0.0f) == (output > originalTarget))
		{
			output = originalTarget;
			currentVelocity = deltaTime > 0.0f ? (output - originalTarget) / deltaTime : 0.0f;
		}
		return output;
	}
}
