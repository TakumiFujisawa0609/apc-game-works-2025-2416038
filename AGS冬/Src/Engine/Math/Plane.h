#pragma once

#include "Engine/Math/Vector3.h"

// 平面（Unity の Plane 相当）
// 「法線・点 + 距離 >= 0」の側を表とする。
class Plane
{
public:
	Plane();

	/// <summary>
	/// 平面の式 ax + by + cz + d = 0 の係数から作る（法線は長さ 1 にそろえる）
	/// </summary>
	/// <param name="a">x の係数</param>
	/// <param name="b">y の係数</param>
	/// <param name="c">z の係数</param>
	/// <param name="d">定数</param>
	Plane(float a, float b, float c, float d);

	/// <summary>
	/// 法線を返す
	/// </summary>
	/// <returns>法線（長さ 1）</returns>
	const Vector3& GetNormal() const;

	/// <summary>
	/// 原点からの距離（式の d）を返す
	/// </summary>
	/// <returns>原点からの距離</returns>
	float GetDistance() const;

	/// <summary>
	/// 点までの符号付き距離を求める
	/// </summary>
	/// <param name="point">点</param>
	/// <returns>表側なら正、裏側なら負の距離</returns>
	float GetDistanceToPoint(const Vector3& point) const;

private:
	Vector3 normal_ = Vector3(0.0f, 1.0f, 0.0f);
	float distance_ = 0.0f;
};
