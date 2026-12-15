// 光が当たる、ふつうのシェーダー（PrimitiveRenderer・MeshRenderer の既定）
//   色 = テクスチャ × _BaseColor × 頂点色 ×（環境光 ＋ 光の色 × N・L）＋ ハイライト
//   立方体の上面（uv2.x = 1）は _CheckerTiles が 0 でなければ市松模様にする
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
	float4 _CheckerColor = float4(1.0f, 1.0f, 1.0f, 1.0f);
	float2 _CheckerTiles = float2(0.0f, 0.0f);	// 市松模様のマス数（0 なら模様なし）
	float _Specular = 0.0f;						// ハイライトの強さ（0〜1）
	float _Smoothness = 0.5f;					// ハイライトの鋭さ（0〜1）
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

float4 main(Varyings input) : SV_TARGET0
{
	// 市松模様（マスの番号の和が奇数なら 2 色目）
	float4 baseColor = _BaseColor;
	if (input.uv2.x > 0.5f && _CheckerTiles.x > 0.0f)
	{
		float2 cell = floor(input.uv * _CheckerTiles);
		if (fmod(cell.x + cell.y, 2.0f) >= 1.0f)
		{
			baseColor = float4(_CheckerColor.rgb, _BaseColor.a);
		}
	}

	float4 albedo = _MainTex.Sample(_MainTexSampler, input.uv) * baseColor * input.color;
	float3 normal = normalize(input.worldNormal);
	float3 color = albedo.rgb * ComputeLighting(normal);

	// ハイライト（Blinn-Phong）
	if (_Specular > 0.0f)
	{
		float3 toCamera = normalize(_CameraPosition.xyz - input.worldPosition);
		float3 halfVector = normalize(toCamera - _LightDirection.xyz);
		float power = exp2(_Smoothness * 10.0f + 1.0f);
		color += _LightColor.rgb * _Specular * pow(saturate(dot(normal, halfVector)), power);
	}
	return float4(color, albedo.a);
}
