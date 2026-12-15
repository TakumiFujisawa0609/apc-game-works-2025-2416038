// 色調補正（色相・彩度・明るさ・コントラスト・ガンマ）
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float _HueShift = 0.0f;		// 色相をずらす角度（度）
	float _Saturation = 0.0f;	// -1 で白黒、0 でそのまま、+ で鮮やか
	float _Brightness = 0.0f;	// 足す明るさ（-1〜1）
	float _Contrast = 0.0f;		// -1〜1（0 でそのまま）
	float _Gamma = 1.0f;		// 1 でそのまま、大きいほど暗いところが明るくなる
};

// RGB → HSV（色相・彩度・明度。どれも 0〜1）
float3 RgbToHsv(float3 color)
{
	float4 k = float4(0.0f, -1.0f / 3.0f, 2.0f / 3.0f, -1.0f);
	float4 p = color.g < color.b ? float4(color.bg, k.wz) : float4(color.gb, k.xy);
	float4 q = color.r < p.x ? float4(p.xyw, color.r) : float4(color.r, p.yzx);
	float d = q.x - min(q.w, q.y);
	float e = 1.0e-10f;
	return float3(abs(q.z + (q.w - q.y) / (6.0f * d + e)), d / (q.x + e), q.x);
}

// HSV → RGB
float3 HsvToRgb(float3 hsv)
{
	float3 p = abs(frac(hsv.xxx + float3(1.0f, 2.0f / 3.0f, 1.0f / 3.0f)) * 6.0f - 3.0f);
	return hsv.z * lerp(float3(1.0f, 1.0f, 1.0f), saturate(p - 1.0f), hsv.y);
}

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float3 color = SampleSource(input.uv).rgb;

	if (_HueShift != 0.0f)
	{
		float3 hsv = RgbToHsv(color);
		hsv.x = frac(hsv.x + _HueShift / 360.0f);
		color = HsvToRgb(hsv);
	}

	color = lerp(Luminance(color).xxx, color, 1.0f + _Saturation);
	color += _Brightness;

	// 上げるときは両端を切り詰めて広げ、下げるときは幅を狭める
	float contrast = clamp(_Contrast, -1.0f, 0.95f);
	float factor = contrast > 0.0f ? 1.0f / (1.0f - contrast) : 1.0f + contrast;
	color = (color - 0.5f) * factor + 0.5f;

	color = pow(saturate(color), 1.0f / max(_Gamma, 0.01f));
	return float4(color, 1.0f);
}
