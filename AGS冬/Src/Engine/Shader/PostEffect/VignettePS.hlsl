// ビネット（画面の四隅を暗くする）
//   中心からの距離が _InnerRadius を超えたところから、_Smoothness の幅で _VignetteColor に近づける
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _VignetteColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
	float _Intensity = 0.35f;
	float _Smoothness = 0.9f;
	float _InnerRadius = 0.45f;	// 中心から角までを約 1.4 としたときの位置
};

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float3 color = SampleSource(input.uv).rgb;
	float distanceFromCenter = length(input.uv * 2.0f - 1.0f);
	float amount = smoothstep(_InnerRadius, _InnerRadius + max(_Smoothness, 0.01f), distanceFromCenter);
	return float4(lerp(color, _VignetteColor.rgb, amount * saturate(_Intensity)), 1.0f);
}
