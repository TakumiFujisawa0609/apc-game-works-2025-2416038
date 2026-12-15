#include "Engine/Rendering/Gizmos.h"

#include <cmath>
#include <DxLib.h>
#include "Engine/Math/Mathf.h"

Color Gizmos::color_ = Color(1.0f, 1.0f, 1.0f, 1.0f);

void Gizmos::SetColor(const Color& color)
{
	color_ = color;
	if (color.a < 1.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(Mathf::Clamp01(color.a) * 255.0f));
	}
	else
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

Color Gizmos::GetColor()
{
	return color_;
}

void Gizmos::DrawLine(const Vector3& start, const Vector3& end)
{
	DrawLine3D(start.ToDxVector(), end.ToDxVector(), color_.ToDxColor());
}

void Gizmos::DrawRay(const Vector3& start, const Vector3& direction)
{
	DrawLine(start, start + direction);
}

void Gizmos::DrawArrow(const Vector3& start, const Vector3& direction)
{
	const float length = direction.Magnitude();
	if (length < 1.0e-5f)
	{
		return;
	}
	const Vector3 end = start + direction;
	DrawLine(start, end);

	// 矢じり（先端から少し戻った位置に 4 本）
	const Vector3 forward = direction / length;
	Vector3 tangent;
	Vector3 bitangent;
	MakeBasis(forward, tangent, bitangent);
	const float headLength = Mathf::Min(0.25f, length * 0.3f);
	const Vector3 headBase = end - forward * headLength;
	const float headWidth = headLength * 0.5f;
	DrawLine(end, headBase + tangent * headWidth);
	DrawLine(end, headBase - tangent * headWidth);
	DrawLine(end, headBase + bitangent * headWidth);
	DrawLine(end, headBase - bitangent * headWidth);
}

void Gizmos::DrawWireCube(const Vector3& center, const Vector3& size)
{
	DrawWireBox(center, Quaternion::IDENTITY, size);
}

void Gizmos::DrawWireBox(const Vector3& center, const Quaternion& rotation, const Vector3& size)
{
	const Vector3 half = size * 0.5f;
	Vector3 corners[8];
	for (int i = 0; i < 8; ++i)
	{
		const Vector3 local(
			(i & 1) != 0 ? half.x : -half.x,
			(i & 2) != 0 ? half.y : -half.y,
			(i & 4) != 0 ? half.z : -half.z);
		corners[i] = center + rotation * local;
	}

	// ビットが 1 つだけ違う角どうしを結ぶと 12 本の辺になる
	for (int i = 0; i < 8; ++i)
	{
		for (int bit = 1; bit < 8; bit <<= 1)
		{
			const int j = i | bit;
			if (j != i)
			{
				DrawLine(corners[i], corners[j]);
			}
		}
	}
}

void Gizmos::DrawWireSphere(const Vector3& center, float radius)
{
	DrawCircle(center, Vector3::UP, radius);
	DrawCircle(center, Vector3::RIGHT, radius);
	DrawCircle(center, Vector3::FORWARD, radius);
}

void Gizmos::DrawWireCapsule(const Vector3& start, const Vector3& end, float radius)
{
	Vector3 axis = end - start;
	if (axis.SqrMagnitude() < 1.0e-10f)
	{
		DrawWireSphere(start, radius);
		return;
	}
	axis.Normalize();

	Vector3 tangent;
	Vector3 bitangent;
	MakeBasis(axis, tangent, bitangent);

	// 両端の円
	DrawCircle(start, axis, radius);
	DrawCircle(end, axis, radius);

	// 側面の 4 本
	DrawLine(start + tangent * radius, end + tangent * radius);
	DrawLine(start - tangent * radius, end - tangent * radius);
	DrawLine(start + bitangent * radius, end + bitangent * radius);
	DrawLine(start - bitangent * radius, end - bitangent * radius);

	// 両端の半球（2 方向の半円）。法線 n の回りに from を回すと、途中で n × from の向きを通る
	DrawArc(end, bitangent, -tangent, 180.0f, radius);
	DrawArc(end, tangent, bitangent, 180.0f, radius);
	DrawArc(start, bitangent, tangent, 180.0f, radius);
	DrawArc(start, tangent, -bitangent, 180.0f, radius);
}

void Gizmos::DrawCircle(const Vector3& center, const Vector3& normal, float radius)
{
	Vector3 tangent;
	Vector3 bitangent;
	MakeBasis(normal.Normalized(), tangent, bitangent);
	DrawArc(center, normal, tangent, 360.0f, radius);
}

void Gizmos::DrawArc(const Vector3& center, const Vector3& normal, const Vector3& from, float angle, float radius)
{
	const Vector3 axis = normal.Normalized();
	const int segments = static_cast<int>(Mathf::Max(4.0f, CIRCLE_SEGMENTS * Mathf::Abs(angle) / 360.0f));
	Vector3 previous = center + from * radius;
	for (int i = 1; i <= segments; ++i)
	{
		const float currentAngle = angle * static_cast<float>(i) / static_cast<float>(segments);
		const Vector3 current = center + (Quaternion::AngleAxis(currentAngle, axis) * from) * radius;
		DrawLine(previous, current);
		previous = current;
	}
}

void Gizmos::DrawCross(const Vector3& point, float size)
{
	const float half = size * 0.5f;
	DrawLine(point - Vector3::RIGHT * half, point + Vector3::RIGHT * half);
	DrawLine(point - Vector3::UP * half, point + Vector3::UP * half);
	DrawLine(point - Vector3::FORWARD * half, point + Vector3::FORWARD * half);
}

void Gizmos::DrawGrid(const Vector3& center, float halfSize, float spacing)
{
	if (spacing <= 0.0f)
	{
		return;
	}
	const int lineCount = static_cast<int>(halfSize / spacing);
	for (int i = -lineCount; i <= lineCount; ++i)
	{
		const float offset = i * spacing;
		DrawLine(center + Vector3(offset, 0.0f, -halfSize), center + Vector3(offset, 0.0f, halfSize));
		DrawLine(center + Vector3(-halfSize, 0.0f, offset), center + Vector3(halfSize, 0.0f, offset));
	}
}

void Gizmos::DrawAxes(const Vector3& origin, float length)
{
	const Color previous = color_;
	SetColor(Color::RED);
	DrawArrow(origin, Vector3::RIGHT * length);
	SetColor(Color::GREEN);
	DrawArrow(origin, Vector3::UP * length);
	SetColor(Color::BLUE);
	DrawArrow(origin, Vector3::FORWARD * length);
	SetColor(previous);
}

void Gizmos::MakeBasis(const Vector3& normal, Vector3& outTangent, Vector3& outBitangent)
{
	// normal とあまり平行でない軸を選んで外積をとる
	const Vector3 helper = Mathf::Abs(normal.y) < 0.99f ? Vector3::UP : Vector3::RIGHT;
	outTangent = Vector3::Cross(helper, normal).Normalized();
	outBitangent = Vector3::Cross(normal, outTangent).Normalized();
}
