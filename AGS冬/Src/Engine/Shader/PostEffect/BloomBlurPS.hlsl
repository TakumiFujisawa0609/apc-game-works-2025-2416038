// ブルーム 2: 一方向にぼかす（9 点のガウスぼかし。横と縦で 2 回使う）
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float2 _Direction = float2(1.0f, 0.0f);	// ぼかす向きと広さ（ピクセル単位）
};

static const float WEIGHTS[5] = { 0.227027f, 0.1945946f, 0.1216216f, 0.054054f, 0.016216f };

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float2 offsetStep = _Direction * _MainTex_TexelSize.xy;
	float3 color = SampleSource(input.uv).rgb * WEIGHTS[0];
	[unroll]
	for (int i = 1; i < 5; ++i)
	{
		color += SampleSource(input.uv + offsetStep * i).rgb * WEIGHTS[i];
		color += SampleSource(input.uv - offsetStep * i).rgb * WEIGHTS[i];
	}
	return float4(color, 1.0f);
}
