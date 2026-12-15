// ブルーム 1: 縮小しながら明るいところだけ取り出す
//   4 点を平均して縮小し、いちばん明るい成分が _Threshold を超えた分だけ残す（境目は _SoftKnee でなめらかに）
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float _Threshold = 0.8f;	// 0〜1
	float _SoftKnee = 0.5f;	// 0〜1
};

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float2 texel = _MainTex_TexelSize.xy;
	float3 color = (SampleSource(input.uv + texel * float2(-1.0f, -1.0f)).rgb
		+ SampleSource(input.uv + texel * float2(1.0f, -1.0f)).rgb
		+ SampleSource(input.uv + texel * float2(-1.0f, 1.0f)).rgb
		+ SampleSource(input.uv + texel * float2(1.0f, 1.0f)).rgb) * 0.25f;

	float brightness = max(color.r, max(color.g, color.b));
	float knee = _Threshold * _SoftKnee + 0.00001f;
	float soft = clamp(brightness - _Threshold + knee, 0.0f, 2.0f * knee);
	soft = soft * soft / (4.0f * knee);
	float contribution = max(soft, brightness - _Threshold) / max(brightness, 0.00001f);
	return float4(color * contribution, 1.0f);
}
