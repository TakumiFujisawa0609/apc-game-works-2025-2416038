// ブルーム 3: ぼかした光を元の画像に足す
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float _Intensity = 0.7f;	// 足すときの倍率
	float _DebugView = 0.0f;	// 1 なら光だけを表示する
};

Texture2D _BloomTex : register(t1);
SamplerState _BloomTexSampler : register(s1);

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float3 bloom = _BloomTex.Sample(_BloomTexSampler, input.uv).rgb * _Intensity;
	float3 source = SampleSource(input.uv).rgb;
	return float4(_DebugView > 0.5f ? bloom : source + bloom, 1.0f);
}
