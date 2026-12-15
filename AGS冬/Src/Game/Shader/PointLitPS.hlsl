// 点光源 1 つで照らすシェーダー（タイトルの「暗いスタジオで、テレビのまわりだけ明るい」見た目）
//   色 = テクスチャ × _BaseColor ×（環境光 ＋ 平行光 ＋ 点光源）＋ テクスチャ × _Emission
//   旧版のタイトルが DxLib の点光源（ChangeLightTypePoint）と自己発光で作っていた見た目を、シェーダーで作り直したもの。
//   点光源の位置・色・届く距離は TitleScene が入れる。
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
	float4 _PointLightPosition = float4(0.0f, 5.0f, 0.0f, 0.0f);	// xyz: 点光源の位置（ワールド）
	float4 _PointLightColor = float4(1.0f, 0.95f, 0.85f, 1.0f);	// rgb: 色 × 強さ
	float4 _PointLightAttenuation = float4(0.0f, 0.1f, 0.0f, 0.0f);	// xyz: 弱まり方（DxLib と同じ 1 / (x + y・距離 + z・距離²)。距離は m）
	float _PointLightRange = 10.0f;									// 届く距離（m。これより遠いと当たらない）
	float _Emission = 0.0f;											// 自分で光る強さ（0〜1）
	float _DirectionalStrength = 0.3f;								// 平行光（シーンのライト）の効き具合
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

float4 main(Varyings input) : SV_TARGET0
{
	float4 albedo = _MainTex.Sample(_MainTexSampler, input.uv) * _BaseColor * input.color;
	float3 normal = normalize(input.worldNormal);

	// 点光源：旧版の DxLib の点光源と同じ式で弱める（届く距離の手前 1 割で、なめらかに 0 にする）
	float3 toLight = _PointLightPosition.xyz - input.worldPosition;
	float distance = length(toLight);
	float3 k = _PointLightAttenuation.xyz;
	float attenuation = saturate(1.0f / max(k.x + k.y * distance + k.z * distance * distance, 0.0001f));
	attenuation *= saturate((_PointLightRange - distance) / max(_PointLightRange * 0.1f, 0.001f));
	float pointDiffuse = saturate(dot(normal, toLight / max(distance, 0.0001f)));

	float3 lighting = _AmbientColor.rgb * _DirectionalStrength
		+ _LightColor.rgb * saturate(dot(normal, -_LightDirection.xyz)) * _DirectionalStrength
		+ _PointLightColor.rgb * pointDiffuse * attenuation;
	float3 color = albedo.rgb * lighting + albedo.rgb * _Emission;
	return float4(color, albedo.a);
}
