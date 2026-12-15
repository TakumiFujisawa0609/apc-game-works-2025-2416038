#pragma once

#include "Engine/Math/Vector3.h"

class Collider;

// レイキャストの結果（Unity の RaycastHit 相当）
struct RaycastHit
{
	Vector3 point;					// 当たった位置
	Vector3 normal;					// 当たった面の法線
	float distance = 0.0f;			// 始点からの距離
	Collider* collider = nullptr;	// 当たったコライダ
};
