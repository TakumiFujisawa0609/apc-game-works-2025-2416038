#pragma once

#include <cstdint>
#include <DxLib.h>

class Material;
class Mesh;

// 描画命令 1 つ（「このメッシュのこのサブメッシュを、このマテリアルで、この行列で描く」）
// Renderer は自分で描かず、これを RenderQueue に積むだけにする。
// 描く順番は RenderQueue が sortKey でまとめて決める（不透明は手前から、半透明は奥から）。
struct DrawCommand
{
	const Mesh* mesh = nullptr;				// メッシュ
	int subMeshIndex = 0;					// サブメッシュの番号
	const Material* material = nullptr;		// マテリアル
	MATRIX objectToWorld;					// モデル → ワールドの行列
	uint64_t sortKey = 0;					// 並べ替えの鍵（小さいほど先に描く）
};
