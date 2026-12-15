#pragma once

#include "Engine/Math/Frustum.h"
#include "Engine/Math/Vector3.h"

// 1 回の描画で使うカメラの情報（Unity の CameraData / CullingParameters 相当）
// Camera::CreateRenderView で作り、カリング・並べ替え・ビルボードなどの計算に渡す。
struct RenderView
{
	Vector3 position;					// カメラの位置
	Vector3 forward = Vector3(0.0f, 0.0f, 1.0f);	// 前方向
	Vector3 right = Vector3(1.0f, 0.0f, 0.0f);		// 右方向
	Vector3 up = Vector3(0.0f, 1.0f, 0.0f);			// 上方向
	float farClip = 1000.0f;			// Far クリップ距離（並べ替えの奥行きを 0〜1 にするのに使う）
	Frustum frustum;					// 映る範囲
};
