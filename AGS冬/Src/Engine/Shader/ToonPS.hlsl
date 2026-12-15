// トゥーン（アニメ調）シェーダーのサンプル
//   明るさを段階に分け、ふちを光らせる。インスペクタのマテリアルの「シェーダー」で選ぶか、
//   C++ で renderer->GetMaterial().SetShader(Shader::Find("Toon")) とすると使える
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
	float4 _RimColor = float4(1.0f, 1.0f, 1.0f, 0.35f);	// a: 強さ
	float _Steps = 2.0f;								// 明るさの段階の数（1〜6）
	float _ShadowStrength = 0.45f;						// 影の濃さ（0〜1）
	float _RimPower = 3.0f;								// ふちの光の細さ
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

float4 main(Varyings input) : SV_TARGET0
{
	float4 albedo = _MainTex.Sample(_MainTexSampler, input.uv) * _BaseColor * input.color;
	float3 normal = normalize(input.worldNormal);

	// 光の当たり方を段階に分ける
	float lambert = saturate(dot(normal, -_LightDirection.xyz));
	float steps = max(_Steps, 1.0f);
	float banded = floor(lambert * steps + 0.5f) / steps;
	float3 light = lerp(float3(1.0f, 1.0f, 1.0f) - _ShadowStrength, float3(1.0f, 1.0f, 1.0f), banded) * (_LightColor.rgb + _AmbientColor.rgb);

	// ふち（カメラから見て横を向いている面）を光らせる
	float3 toCamera = normalize(_CameraPosition.xyz - input.worldPosition);
	float rim = pow(1.0f - saturate(dot(normal, toCamera)), _RimPower) * _RimColor.a;

	return float4(albedo.rgb * light + _RimColor.rgb * rim, albedo.a);
}
