#pragma once

#include "Engine/Math/Bounds.h"
#include "Engine/Physics/CollisionShape.h"

// 詳細判定（ナローフェーズ）
// 広域判定（DynamicAabbTree）で「箱が重なっている」と分かった組だけを、本当の形で調べる。
// 形の組み合わせ（球・カプセル・箱）ごとの計算を Geometry に振り分ける窓口。
namespace Narrowphase
{
	/// <summary>
	/// 球の形を作る
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="radius">半径</param>
	/// <returns>形</returns>
	CollisionShape MakeSphere(const Vector3& center, float radius);

	/// <summary>
	/// カプセルの形を作る
	/// </summary>
	/// <param name="start">線分の始点</param>
	/// <param name="end">線分の終点</param>
	/// <param name="radius">半径</param>
	/// <returns>形</returns>
	CollisionShape MakeCapsule(const Vector3& start, const Vector3& end, float radius);

	/// <summary>
	/// 回転した箱の形を作る
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="rotation">回転</param>
	/// <param name="halfExtents">各軸の半分の大きさ</param>
	/// <returns>形</returns>
	CollisionShape MakeBox(const Vector3& center, const Quaternion& rotation, const Vector3& halfExtents);

	/// <summary>
	/// 形を囲む軸に平行な箱を求める（広域判定に入れる箱）
	/// </summary>
	/// <param name="shape">形</param>
	/// <returns>形を囲む箱</returns>
	Bounds ComputeBounds(const CollisionShape& shape);

	/// <summary>
	/// a が b にめり込んでいるかを調べる
	/// </summary>
	/// <param name="a">押し出される側の形</param>
	/// <param name="b">相手の形</param>
	/// <param name="outNormal">a を押し出す向き（長さ 1）</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点（だいたい b の表面上）</param>
	/// <returns>めり込んでいれば true</returns>
	bool ComputePenetration(const CollisionShape& a, const CollisionShape& b, Vector3& outNormal, float& outDepth, Vector3& outPoint);

	/// <summary>
	/// 2 つの形が重なっているか（トリガーの判定用）
	/// </summary>
	/// <param name="a">形 1</param>
	/// <param name="b">形 2</param>
	/// <returns>重なっていれば true</returns>
	bool Overlaps(const CollisionShape& a, const CollisionShape& b);

	/// <summary>
	/// レイが形に当たるかを調べる
	/// </summary>
	/// <param name="shape">形</param>
	/// <param name="origin">始点</param>
	/// <param name="direction">向き（長さ 1）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="outDistance">当たった距離</param>
	/// <param name="outNormal">当たった面の法線</param>
	/// <returns>maxDistance までに当たれば true</returns>
	bool Raycast(const CollisionShape& shape, const Vector3& origin, const Vector3& direction, float maxDistance,
		float& outDistance, Vector3& outNormal);
}
