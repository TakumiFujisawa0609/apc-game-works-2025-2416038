#pragma once

#include "Engine/Math/Vector3.h"

// 軸に平行な箱（AABB。Unity の Bounds 相当）
// カリングと当たり判定の広域判定（ブロードフェーズ）で「だいたいどこにあるか」を表すのに使う。
// 最小・最大の角で持つ（重なり判定が比較だけで済むため）。
class Bounds
{
public:
	// 空の箱（何も含まない。Encapsulate で広げて使う）
	Bounds();

	/// <summary>
	/// 最小・最大の角から作る
	/// </summary>
	/// <param name="min">最小の角</param>
	/// <param name="max">最大の角</param>
	Bounds(const Vector3& min, const Vector3& max);

	/// <summary>
	/// 中心と半分の大きさから作る
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="extents">各軸の半分の大きさ</param>
	/// <returns>箱</returns>
	static Bounds FromCenterExtents(const Vector3& center, const Vector3& extents);

	/// <summary>
	/// 2 つの箱を両方含む箱を作る
	/// </summary>
	/// <param name="a">箱 1</param>
	/// <param name="b">箱 2</param>
	/// <returns>両方を含む箱</returns>
	static Bounds Union(const Bounds& a, const Bounds& b);

	/// <summary>
	/// 最小の角を返す
	/// </summary>
	/// <returns>最小の角</returns>
	const Vector3& GetMin() const;

	/// <summary>
	/// 最大の角を返す
	/// </summary>
	/// <returns>最大の角</returns>
	const Vector3& GetMax() const;

	/// <summary>
	/// 中心を返す
	/// </summary>
	/// <returns>中心</returns>
	Vector3 GetCenter() const;

	/// <summary>
	/// 各軸の半分の大きさを返す
	/// </summary>
	/// <returns>各軸の半分の大きさ</returns>
	Vector3 GetExtents() const;

	/// <summary>
	/// 大きさを返す
	/// </summary>
	/// <returns>大きさ</returns>
	Vector3 GetSize() const;

	/// <summary>
	/// 中身がある（空でない）か
	/// </summary>
	/// <returns>空でなければ true</returns>
	bool IsValid() const;

	/// <summary>
	/// 点を含むように広げる
	/// </summary>
	/// <param name="point">点</param>
	void Encapsulate(const Vector3& point);

	/// <summary>
	/// 箱を含むように広げる
	/// </summary>
	/// <param name="bounds">箱</param>
	void Encapsulate(const Bounds& bounds);

	/// <summary>
	/// 全方向に広げた箱を返す
	/// </summary>
	/// <param name="amount">広げる距離</param>
	/// <returns>広げた箱</returns>
	Bounds Expanded(float amount) const;

	/// <summary>
	/// 重なっているか（接しているだけでも true）
	/// </summary>
	/// <param name="other">相手の箱</param>
	/// <returns>重なっていれば true</returns>
	bool Intersects(const Bounds& other) const;

	/// <summary>
	/// 相手を丸ごと含んでいるか
	/// </summary>
	/// <param name="other">相手の箱</param>
	/// <returns>含んでいれば true</returns>
	bool Contains(const Bounds& other) const;

	/// <summary>
	/// 表面積（BVH を作るときの「どちらに入れると得か」の目安に使う）
	/// </summary>
	/// <returns>表面積</returns>
	float GetSurfaceArea() const;

	/// <summary>
	/// レイが箱に入る距離を求める（スラブ法）
	/// </summary>
	/// <param name="origin">レイの始点</param>
	/// <param name="direction">レイの向き（長さ 1）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="outDistance">箱に入る距離（始点が中なら 0）</param>
	/// <returns>maxDistance までに当たれば true</returns>
	bool IntersectRay(const Vector3& origin, const Vector3& direction, float maxDistance, float& outDistance) const;

	/// <summary>
	/// 行列で動かした後の箱を求める（回転すると箱は大きくなる）
	/// </summary>
	/// <param name="axisX">変換後の X 軸（拡大率込み）</param>
	/// <param name="axisY">変換後の Y 軸（拡大率込み）</param>
	/// <param name="axisZ">変換後の Z 軸（拡大率込み）</param>
	/// <param name="position">平行移動</param>
	/// <returns>動かした後の箱（ワールドの軸に平行）</returns>
	Bounds Transformed(const Vector3& axisX, const Vector3& axisY, const Vector3& axisZ, const Vector3& position) const;

private:
	Vector3 min_;
	Vector3 max_;
};
