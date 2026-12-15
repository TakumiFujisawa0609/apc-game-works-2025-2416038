// 光の壁（半透明の壁に、丸い穴が 1 つ空いている）
//   穴の位置はワールド座標で受け取る（壁が動いても穴がずれないように、毎フレーム C++ から入れる）。
//   穴のふちを明るく光らせて、どこを通ればいいかを遠くからでも分かるようにする。
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(0.35f, 0.85f, 1.0f, 0.3f);	// rgb: 壁の色 a: 濃さ
	float4 _RimColor = float4(1.0f, 1.0f, 1.0f, 1.0f);		// rgb: 穴のふちの色
	float4 _HoleCenter = float4(0.0f, 1.0f, 0.0f, 0.0f);	// xyz: 穴の中心（ワールド）
	float4 _WallNormal = float4(1.0f, 0.0f, 0.0f, 0.0f);	// xyz: 壁が進む向き
	float _HoleRadius = 1.2f;								// 穴の半径（m）
	float _Intensity = 1.6f;								// 明るさ
	float _Appear = 1.0f;									// 出てくる・消える（0〜1）
	float _Danger = 0.0f;									// 発動中（1）は少し明るくする
};

float4 main(Varyings input) : SV_TARGET0
{
	// 穴の中心からの距離（壁の面の上で測る）
	float3 offset = input.worldPosition - _HoleCenter.xyz;
	offset -= _WallNormal.xyz * dot(offset, _WallNormal.xyz);
	float distance = length(offset);
	float antiAlias = fwidth(distance) + 0.002f;
	float inHole = 1.0f - smoothstep(_HoleRadius - antiAlias, _HoleRadius + antiAlias, distance);
	clip(0.999f - inHole);

	// 壁の模様：横の走査線と、1 m ごとの格子
	float3 side = normalize(cross(float3(0.0f, 1.0f, 0.0f), _WallNormal.xyz));
	float lateral = dot(input.worldPosition, side);
	float height = input.worldPosition.y;
	float scan = 0.65f + 0.35f * sin(height * 9.0f - _Time.x * 5.0f);
	float2 cell = abs(frac(float2(lateral, height)) - 0.5f);
	float gridWidth = fwidth(lateral) + fwidth(height) + 0.01f;
	float grid = 1.0f - smoothstep(0.0f, gridWidth * 1.5f, 0.5f - max(cell.x, cell.y));

	// 穴のふちの光（外側へなめらかに消える）と、壁のふち
	float rim = exp(-max(distance - _HoleRadius, 0.0f) * 5.0f);
	float2 edgeUv = min(input.uv, 1.0f - input.uv);
	float edge = 1.0f - smoothstep(0.0f, 0.025f, min(edgeUv.x, edgeUv.y));

	float brightness = _Intensity * (1.0f + _Danger * 0.4f);
	float3 color = _BaseColor.rgb * brightness * (scan + grid * 0.8f + edge * 1.5f) + _RimColor.rgb * rim * 2.5f;
	float alpha = _BaseColor.a * scan + grid * 0.25f + edge * 0.5f + rim * 0.9f;
	alpha = saturate(alpha) * (1.0f - inHole) * saturate(_Appear);
	return float4(color, alpha);
}