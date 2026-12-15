#pragma once

#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"

// 当たり判定の形の種類
enum class SHAPE_TYPE
{
	SPHERE,		// 球
	CAPSULE,	// カプセル（線分 + 半径）
	BOX,		// 回転した箱（OBB）
};

// 当たり判定に使う形（ワールド座標）
// Collider（コンポーネント）は「どんな形か」をこれで渡すだけで、計算は Narrowphase がまとめて受け持つ。
// こうしておくと、形の組み合わせごとの計算が 1 か所に集まり、コンポーネント側は Transform との対応だけを書けばよい。
struct CollisionShape
{
	SHAPE_TYPE type = SHAPE_TYPE::SPHERE;	// 種類
	Vector3 start;							// 球・カプセル：線分の始点（球は start = end = 中心）。箱：中心
	Vector3 end;							// 球・カプセル：線分の終点
	float radius = 0.0f;					// 球・カプセル：半径
	Quaternion rotation;					// 箱：回転
	Vector3 halfExtents;					// 箱：各軸の半分の大きさ
};
