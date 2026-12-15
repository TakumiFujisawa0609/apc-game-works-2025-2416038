// 色収差のサンプル（画面の端ほど赤と青がずれる）
//   C++ を書かずに使えるポストエフェクトの例。メインカメラの GameObject に
//   AddComponent<ShaderPostEffect>("ChromaticAberration") すると使える
#include "PostEffectCommon.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float _Strength = 0.006f;	// ずれる量（画面の幅に対する割合。0〜0.03 くらい）
};

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	float2 offset = (input.uv - 0.5f) * _Strength;
	float red = SampleSource(input.uv - offset).r;
	float green = SampleSource(input.uv).g;
	float blue = SampleSource(input.uv + offset).b;
	return float4(red, green, blue, 1.0f);
}
