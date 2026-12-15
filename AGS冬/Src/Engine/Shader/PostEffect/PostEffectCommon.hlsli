// ポストエフェクトのシェーダーで使う定義
//   頂点シェーダーは PostEffectVS（全部のポストエフェクトで共通）。各エフェクトはピクセルシェーダー（名前PS.hlsl）だけを書けばよい。
//   元の画像は _MainTex、その大きさは _MainTex_TexelSize（Common.hlsli）で分かる。
#ifndef POST_EFFECT_COMMON_HLSLI
#define POST_EFFECT_COMMON_HLSLI

#include "Common.hlsli"

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

struct PostEffectVaryings
{
	float4 position : SV_POSITION;
	float2 uv : TEXCOORD0;	// 左上が (0, 0)、右下が (1, 1)
};

// 元の画像の色を読む
float4 SampleSource(float2 uv)
{
	return _MainTex.Sample(_MainTexSampler, uv);
}

#endif
