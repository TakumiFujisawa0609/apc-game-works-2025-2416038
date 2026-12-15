// 光の影響を受けないシェーダー（色 = テクスチャ × _BaseColor × 頂点色）
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

float4 main(Varyings input) : SV_TARGET0
{
	return _MainTex.Sample(_MainTexSampler, input.uv) * _BaseColor * input.color;
}
