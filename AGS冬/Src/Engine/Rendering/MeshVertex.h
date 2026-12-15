#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Math/Vector2.h"
#include "Engine/Math/Vector3.h"

// メッシュの頂点 1 つ
// GPU には DxLib の VERTEX3DSHADER として送る（HLSL では Common.hlsli の VertexInput で受け取る）。
struct MeshVertex
{
	// 位置（モデルの座標）
	Vector3 position;

	// 法線（モデルの座標）
	Vector3 normal;

	// テクスチャ座標（HLSL の TEXCOORD0）
	Vector2 uv;

	// 2 つ目のテクスチャ座標（HLSL の TEXCOORD1。PrimitiveRenderer は「上面か」の印に使う）
	Vector2 uv2;

	// 頂点色（HLSL の COLOR0）
	Color color = Color(1.0f, 1.0f, 1.0f, 1.0f);
};
