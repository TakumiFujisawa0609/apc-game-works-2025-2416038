#pragma once

#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"

// 当たり判定の計算（形状同士の最近点・めり込み・レイ）
// めり込みの法線は「相手からカプセルを押し出す向き」、接触点は相手の表面上の点。
namespace Geometry
{
	/// <summary>
	/// 線分上で点 p に一番近い点
	/// </summary>
	/// <param name="point">点</param>
	/// <param name="segmentStart">線分の始点</param>
	/// <param name="segmentEnd">線分の終点</param>
	/// <returns>一番近い点</returns>
	Vector3 ClosestPointOnSegment(const Vector3& point, const Vector3& segmentStart, const Vector3& segmentEnd);

	/// <summary>
	/// 2 本の線分の最近点の組
	/// </summary>
	/// <param name="start1">線分1の始点</param>
	/// <param name="end1">線分1の終点</param>
	/// <param name="start2">線分2の始点</param>
	/// <param name="end2">線分2の終点</param>
	/// <param name="outClosest1">線分1上の最近点</param>
	/// <param name="outClosest2">線分2上の最近点</param>
	void ClosestPointsBetweenSegments(const Vector3& start1, const Vector3& end1, const Vector3& start2, const Vector3& end2, Vector3& outClosest1, Vector3& outClosest2);

	/// <summary>
	/// カプセルと球のめり込み
	/// </summary>
	/// <param name="capsuleStart">カプセルの線分の始点</param>
	/// <param name="capsuleEnd">カプセルの線分の終点</param>
	/// <param name="capsuleRadius">カプセルの半径</param>
	/// <param name="sphereCenter">球の中心</param>
	/// <param name="sphereRadius">球の半径</param>
	/// <param name="outNormal">押し出す向き</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点</param>
	/// <returns>めり込んでいるか</returns>
	bool CapsuleVsSphere(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& sphereCenter, float sphereRadius,
		Vector3& outNormal, float& outDepth, Vector3& outPoint);

	/// <summary>
	/// カプセルとカプセルのめり込み
	/// </summary>
	/// <param name="capsuleStart">押し出される側の線分の始点</param>
	/// <param name="capsuleEnd">押し出される側の線分の終点</param>
	/// <param name="capsuleRadius">押し出される側の半径</param>
	/// <param name="otherStart">相手の線分の始点</param>
	/// <param name="otherEnd">相手の線分の終点</param>
	/// <param name="otherRadius">相手の半径</param>
	/// <param name="outNormal">押し出す向き</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点</param>
	/// <returns>めり込んでいるか</returns>
	bool CapsuleVsCapsule(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& otherStart, const Vector3& otherEnd, float otherRadius,
		Vector3& outNormal, float& outDepth, Vector3& outPoint);

	/// <summary>
	/// カプセルと回転した箱のめり込み
	/// </summary>
	/// <param name="capsuleStart">カプセルの線分の始点</param>
	/// <param name="capsuleEnd">カプセルの線分の終点</param>
	/// <param name="capsuleRadius">カプセルの半径</param>
	/// <param name="boxCenter">箱の中心</param>
	/// <param name="boxRotation">箱の回転</param>
	/// <param name="boxHalfExtents">箱の各軸の半分の大きさ</param>
	/// <param name="outNormal">押し出す向き</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点</param>
	/// <returns>めり込んでいるか</returns>
	bool CapsuleVsBox(const Vector3& capsuleStart, const Vector3& capsuleEnd, float capsuleRadius,
		const Vector3& boxCenter, const Quaternion& boxRotation, const Vector3& boxHalfExtents,
		Vector3& outNormal, float& outDepth, Vector3& outPoint);

	/// <summary>
	/// レイと球（始点が中にあるときは当たらない扱い）
	/// </summary>
	/// <param name="origin">レイの始点</param>
	/// <param name="direction">レイの向き（長さ 1）</param>
	/// <param name="center">球の中心</param>
	/// <param name="radius">球の半径</param>
	/// <param name="outDistance">当たった距離</param>
	/// <param name="outNormal">当たった面の法線</param>
	/// <returns>当たったか</returns>
	bool RayVsSphere(const Vector3& origin, const Vector3& direction, const Vector3& center, float radius,
		float& outDistance, Vector3& outNormal);

	/// <summary>
	/// レイとカプセル（始点が中にあるときは当たらない扱い）
	/// </summary>
	/// <param name="origin">レイの始点</param>
	/// <param name="direction">レイの向き（長さ 1）</param>
	/// <param name="capsuleStart">カプセルの線分の始点</param>
	/// <param name="capsuleEnd">カプセルの線分の終点</param>
	/// <param name="radius">カプセルの半径</param>
	/// <param name="outDistance">当たった距離</param>
	/// <param name="outNormal">当たった面の法線</param>
	/// <returns>当たったか</returns>
	bool RayVsCapsule(const Vector3& origin, const Vector3& direction, const Vector3& capsuleStart, const Vector3& capsuleEnd, float radius,
		float& outDistance, Vector3& outNormal);

	/// <summary>
	/// レイと回転した箱（始点が中にあるときは当たらない扱い）
	/// </summary>
	/// <param name="origin">レイの始点</param>
	/// <param name="direction">レイの向き（長さ 1）</param>
	/// <param name="boxCenter">箱の中心</param>
	/// <param name="boxRotation">箱の回転</param>
	/// <param name="boxHalfExtents">箱の各軸の半分の大きさ</param>
	/// <param name="outDistance">当たった距離</param>
	/// <param name="outNormal">当たった面の法線</param>
	/// <returns>当たったか</returns>
	bool RayVsBox(const Vector3& origin, const Vector3& direction, const Vector3& boxCenter, const Quaternion& boxRotation, const Vector3& boxHalfExtents,
		float& outDistance, Vector3& outNormal);

	/// <summary>
	/// 回転した箱どうしのめり込みを求める（分離軸判定：15 本の軸のどれかで離れていれば重ならない）
	/// </summary>
	/// <param name="centerA">箱 A の中心</param>
	/// <param name="rotationA">箱 A の回転</param>
	/// <param name="halfExtentsA">箱 A の各軸の半分の大きさ</param>
	/// <param name="centerB">箱 B の中心</param>
	/// <param name="rotationB">箱 B の回転</param>
	/// <param name="halfExtentsB">箱 B の各軸の半分の大きさ</param>
	/// <param name="outNormal">A を押し出す向き（一番浅い軸）</param>
	/// <param name="outDepth">めり込みの深さ</param>
	/// <param name="outPoint">接触点（A の中心に一番近い B の点）</param>
	/// <returns>重なっていれば true</returns>
	bool BoxVsBox(const Vector3& centerA, const Quaternion& rotationA, const Vector3& halfExtentsA,
		const Vector3& centerB, const Quaternion& rotationB, const Vector3& halfExtentsB,
		Vector3& outNormal, float& outDepth, Vector3& outPoint);
}
