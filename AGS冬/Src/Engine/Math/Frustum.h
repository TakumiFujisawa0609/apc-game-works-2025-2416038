#pragma once

#include <array>
#include "Engine/Math/Bounds.h"
#include "Engine/Math/Plane.h"

namespace DxLib
{
	struct tagMATRIX;
}

// 視錐台と箱の関係
enum class FRUSTUM_TEST
{
	OUTSIDE,	// 完全に外（描かない）
	INTERSECT,	// 一部だけ中
	INSIDE,		// 完全に中（BVH なら、その下は全部調べずに描いてよい）
};

// 視錐台（カメラに映る範囲。6 枚の平面で囲まれた四角すい台）
// カリング（映らない物を描かない）に使う。平面はすべて内側が表。
class Frustum
{
public:
	// 平面の番号
	static constexpr int LEFT = 0;
	static constexpr int RIGHT = 1;
	static constexpr int BOTTOM = 2;
	static constexpr int TOP = 3;
	static constexpr int NEAR_PLANE = 4;
	static constexpr int FAR_PLANE = 5;
	static constexpr int PLANE_COUNT = 6;

	// 角の数（手前 4 つ + 奥 4 つ）
	static constexpr int CORNER_COUNT = 8;

	Frustum();

	/// <summary>
	/// ビュー × 射影の行列から作る（Gribb / Hartmann の方法。DxLib と同じ「ベクトル × 行列」の順、奥行き 0〜1）
	/// </summary>
	/// <param name="viewProjection">ビュー × 射影の行列</param>
	/// <returns>視錐台</returns>
	static Frustum FromMatrix(const DxLib::tagMATRIX& viewProjection);

	/// <summary>
	/// 箱が視錐台の中にあるかを調べる
	/// </summary>
	/// <param name="bounds">箱</param>
	/// <returns>外 / 一部だけ中 / 完全に中</returns>
	FRUSTUM_TEST Test(const Bounds& bounds) const;

	/// <summary>
	/// 箱が少しでも中にあるか
	/// </summary>
	/// <param name="bounds">箱</param>
	/// <returns>少しでも中にあれば true</returns>
	bool Intersects(const Bounds& bounds) const;

	/// <summary>
	/// 平面を返す
	/// </summary>
	/// <param name="index">平面の番号（LEFT など）</param>
	/// <returns>平面</returns>
	const Plane& GetPlane(int index) const;

	/// <summary>
	/// 角を返す（0〜3 が手前、4〜7 が奥。デバッグ表示用）
	/// </summary>
	/// <returns>8 つの角</returns>
	const std::array<Vector3, CORNER_COUNT>& GetCorners() const;

private:
	std::array<Plane, PLANE_COUNT> planes_;
	std::array<Vector3, CORNER_COUNT> corners_;
};
