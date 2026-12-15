#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"

// デバッグ用の線の形を描く（Unity の Gizmos 相当）
// SetColor で色を決めてから Draw〜 を呼ぶ。OnDrawGizmos の中で使う。
class Gizmos
{
public:
	/// <summary>
	/// これから描く線の色を設定する（不透明度も使える）
	/// </summary>
	/// <param name="color">色</param>
	static void SetColor(const Color& color);

	/// <summary>
	/// 今の色
	/// </summary>
	/// <returns>今の色</returns>
	static Color GetColor();

	/// <summary>
	/// 線分を描く
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="end">終点</param>
	static void DrawLine(const Vector3& start, const Vector3& end);

	/// <summary>
	/// 始点から向きの分だけ線を描く
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="direction">向きと長さ</param>
	static void DrawRay(const Vector3& start, const Vector3& direction);

	/// <summary>
	/// 矢印を描く
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="direction">向きと長さ</param>
	static void DrawArrow(const Vector3& start, const Vector3& direction);

	/// <summary>
	/// 軸に平行な箱をワイヤーで描く
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="size">大きさ</param>
	static void DrawWireCube(const Vector3& center, const Vector3& size);

	/// <summary>
	/// 回転した箱をワイヤーで描く
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="rotation">回転</param>
	/// <param name="size">大きさ</param>
	static void DrawWireBox(const Vector3& center, const Quaternion& rotation, const Vector3& size);

	/// <summary>
	/// 球をワイヤーで描く（3 つの円）
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="radius">半径</param>
	static void DrawWireSphere(const Vector3& center, float radius);

	/// <summary>
	/// カプセルをワイヤーで描く
	/// </summary>
	/// <param name="start">線分の始点（下の球の中心）</param>
	/// <param name="end">線分の終点（上の球の中心）</param>
	/// <param name="radius">半径</param>
	static void DrawWireCapsule(const Vector3& start, const Vector3& end, float radius);

	/// <summary>
	/// 円を描く
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="normal">円の面の法線</param>
	/// <param name="radius">半径</param>
	static void DrawCircle(const Vector3& center, const Vector3& normal, float radius);

	/// <summary>
	/// 円弧を描く
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="normal">円の面の法線</param>
	/// <param name="from">開始の向き（normal に垂直、長さ 1）</param>
	/// <param name="angle">角度（度）</param>
	/// <param name="radius">半径</param>
	static void DrawArc(const Vector3& center, const Vector3& normal, const Vector3& from, float angle, float radius);

	/// <summary>
	/// 点の位置に小さな十字を描く
	/// </summary>
	/// <param name="point">位置</param>
	/// <param name="size">大きさ</param>
	static void DrawCross(const Vector3& point, float size);

	/// <summary>
	/// XZ 平面のグリッドを描く
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="halfSize">中心から端までの距離</param>
	/// <param name="spacing">線の間隔</param>
	static void DrawGrid(const Vector3& center, float halfSize, float spacing);

	/// <summary>
	/// XYZ 軸を描く（X:赤 Y:緑 Z:青）
	/// </summary>
	/// <param name="origin">原点</param>
	/// <param name="length">長さ</param>
	static void DrawAxes(const Vector3& origin, float length);

private:
	// 円を何本の線で描くか
	static constexpr int CIRCLE_SEGMENTS = 32;

	/// <summary>
	/// normal に垂直な 2 本の軸を求める
	/// </summary>
	/// <param name="normal">法線</param>
	/// <param name="outTangent">軸1</param>
	/// <param name="outBitangent">軸2</param>
	static void MakeBasis(const Vector3& normal, Vector3& outTangent, Vector3& outBitangent);

	static Color color_;
};
