// レーザーの光（横レーザーのビーム・縦レーザーの光の柱）
//   足し算で重ねる（BLEND_MODE::ADDITIVE）。明るさを 1 より上げて Bloom でにじませる。
//   正面から見える面ほど白い芯、ふちほど色だけになるので、細い箱でも光の棒に見える。
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 0.12f, 0.08f, 1.0f);	// rgb: 光の色
	float4 _CoreColor = float4(1.0f, 0.85f, 0.8f, 1.0f);	// rgb: 芯の色
	float _Intensity = 2.5f;								// 明るさ（1 より上で Bloom が効く）
	float _Charge = 1.0f;									// 0: 予告（暗く、ちらつく）〜 1: 発射
	float _FlowSpeed = 8.0f;								// 光の筋が流れる速さ
	float _Seed = 0.0f;										// ちらつきをずらす値
};

float4 main(Varyings input) : SV_TARGET0
{
	float3 normal = normalize(input.worldNormal);
	float3 viewDirection = normalize(_CameraPosition.xyz - input.worldPosition);
	float facing = saturate(abs(dot(normal, viewDirection)));

	// 芯（正面から見えるところ）と、まわりの光
	float core = pow(facing, 4.0f);
	float glow = 0.35f + 0.65f * facing;

	// 光の筋が流れる（止まって見えないように）
	float along = input.worldPosition.x + input.worldPosition.y + input.worldPosition.z;
	float flow = 0.8f + 0.2f * sin(along * 2.5f - _Time.x * _FlowSpeed + _Seed);
	float flicker = 0.92f + 0.08f * sin(_Time.x * 53.0f + _Seed * 7.0f);

	// 予告の間は暗く、速くちらつかせる（「まだ当たらない」ことが見て分かるように）
	float charging = 0.18f + 0.12f * (0.5f + 0.5f * sin(_Time.x * 28.0f + _Seed));
	float charge = lerp(charging, 1.0f, saturate(_Charge));

	float3 color = lerp(_BaseColor.rgb * glow, _CoreColor.rgb, core * 0.85f) * flow * flicker;
	return float4(color * _Intensity * charge, 1.0f);
}