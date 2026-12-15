// 足元の丸影（BlobShadow）のシェーダー
//   板の中心からの距離で円に切り抜き、ふちをぼかす
//   （半透明・両面・Z 書き込みなしの設定は BlobShadow がマテリアルに入れる）
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(0.0f, 0.0f, 0.0f, 0.5f);
	float _Softness = 0.35f;	// ふちのぼかしの幅（半径に対する割合。0〜1）
};

float4 main(Varyings input) : SV_TARGET0
{
	float distanceFromCenter = length(input.uv * 2.0f - 1.0f);
	float softness = max(_Softness, 0.001f);
	float alpha = _BaseColor.a * (1.0f - smoothstep(1.0f - softness, 1.0f, distanceFromCenter));
	return float4(_BaseColor.rgb, alpha);
}
