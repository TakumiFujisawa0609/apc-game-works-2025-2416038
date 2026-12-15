// 3D 空間の画像（SpriteRenderer）のシェーダー
//   色 = テクスチャ × _BaseColor × 頂点色。ほぼ透明なところは描かない
//   （半透明・両面・Z 書き込みなしの設定は SpriteRenderer がマテリアルに入れる）
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

float4 main(Varyings input) : SV_TARGET0
{
	float4 color = _MainTex.Sample(_MainTexSampler, input.uv) * _BaseColor * input.color;
	// 後ろの半透明のものと重なったときにふちが残らないように
	clip(color.a - 0.004f);
	return color;
}
