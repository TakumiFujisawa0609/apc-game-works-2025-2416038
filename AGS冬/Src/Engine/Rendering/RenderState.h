#pragma once

// 描いた色を、すでに描かれている色とどう混ぜるか（Unity のシェーダーの Blend 相当）
enum class BLEND_MODE
{
	NO_BLEND,	// 上書き（不透明）
	ALPHA,		// 不透明度で混ぜる（半透明）
	ADDITIVE,	// 足す（光）
	MULTIPLY,	// 掛ける（影・色付きガラス）
};

// どちら向きの面を描かないか（Unity のシェーダーの Cull 相当）
enum class CULL_MODE
{
	BACK,	// 裏面を描かない（ふつう）
	FRONT,	// 表面を描かない
	OFF,	// 両面とも描く（板など）
};

// テクスチャの範囲外（0〜1 の外）をどう読むか
enum class TEXTURE_WRAP_MODE
{
	REPEAT,	// くり返す
	CLAMP,	// 端の色をのばす
};

// 描くときの設定（Unity のシェーダーの Queue / Blend / ZWrite / ZTest / Cull 相当）
// Material が持つ（URP の Lit の Surface Type と同じく、マテリアルごとに決める）。
struct RenderState
{
	// 描画順（RenderQueue::OPAQUE_QUEUE など。小さいほど先）
	int renderQueue = 2000;

	// 色の混ぜ方
	BLEND_MODE blendMode = BLEND_MODE::NO_BLEND;

	// どちら向きの面を描かないか
	CULL_MODE cullMode = CULL_MODE::BACK;

	// Z バッファに書き込むか（半透明は書き込まないのがふつう）
	bool isZWrite = true;

	// Z バッファで前後を比べるか
	bool isZTest = true;

	// テクスチャの範囲外の扱い
	TEXTURE_WRAP_MODE wrapMode = TEXTURE_WRAP_MODE::REPEAT;
};
