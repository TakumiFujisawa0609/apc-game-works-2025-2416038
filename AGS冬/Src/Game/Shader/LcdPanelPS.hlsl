// 液晶パネルの床（PrimitiveRenderer の立方体に使う）
//   上面（uv2.x = 1）：液晶の画面。画素ごとに RGB のサブピクセルが並び、すき間が黒く見える。
//                     その上にガラスの映り込み・見る角度による暗さ・警告の縞・映像（_MainTex）を重ねる。
//   側面・底面       ：プラスチックの枠。上のふちに状態の色の LED の線を光らせる。
// 値は Panel コンポーネントが毎フレーム入れる（ImGui のインスペクタからも触れる）。
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BezelColor = float4(0.10f, 0.11f, 0.14f, 1.0f);	// 枠の色
	float4 _IdleColorA = float4(0.05f, 0.35f, 0.75f, 1.0f);	// 待機中の模様の色 1
	float4 _IdleColorB = float4(0.10f, 0.90f, 0.95f, 1.0f);	// 待機中の模様の色 2
	float4 _WarningColor = float4(1.0f, 0.25f, 0.1f, 1.0f);	// 警告の色
	float4 _FlashColor = float4(1.0f, 1.0f, 1.0f, 1.0f);		// 一瞬光らせる色
	float2 _PixelGrid = float2(56.0f, 56.0f);					// 画素の数（横・縦）
	float _Brightness = 1.4f;									// バックライトの明るさ
	float _Power = 1.0f;										// 電源（0：消えている〜1：ついている）
	float _Warning = 0.0f;										// 警告の強さ（0〜1）
	float _Content = 0.0f;										// 映像の割合（0：模様〜1：_MainTex）
	float _Glitch = 0.0f;										// 映像の乱れ（0〜1）
	float _Danger = 0.0f;										// 危険の色合い（0〜1。残り時間が少ないとき）
	float _Flash = 0.0f;										// 一瞬光らせる強さ（0〜1）
	float _Seed = 0.0f;											// パネルごとに模様をずらす値
	float _SubpixelStrength = 1.0f;								// サブピクセルの見えやすさ（0〜1）
	float _Reflection = 0.6f;									// ガラスの映り込みの強さ
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

// 画面のふち（枠）の太さ（UV の割合）
static const float SCREEN_MARGIN = 0.035f;

// 0〜1 の疑似乱数
float Hash(float2 p)
{
	p = frac(p * float2(123.34f, 456.21f));
	p += dot(p, p + 45.32f);
	return frac(p.x * p.y);
}

// 待機中の模様（中心から広がる波 ＋ 斜めに流れる帯 ＋ ときどき光る画素）
float3 IdlePattern(float2 cellId, float2 grid, float time)
{
	float2 centered = (cellId + 0.5f) / grid - 0.5f;
	float ring = sin(length(centered) * 18.0f - time * 2.2f + _Seed * 1.7f) * 0.5f + 0.5f;
	float band = sin((centered.x + centered.y) * 6.0f + time * 0.8f + _Seed) * 0.5f + 0.5f;
	float pattern = saturate(ring * 0.65f + band * 0.35f);
	pattern = pattern * pattern;

	float3 colorA = lerp(_IdleColorA.rgb, float3(0.55f, 0.03f, 0.05f), _Danger);
	float3 colorB = lerp(_IdleColorB.rgb, float3(1.0f, 0.35f, 0.15f), _Danger);
	float3 color = lerp(colorA * 0.35f, colorB, pattern);

	// ときどき光る画素（0.25 秒ごとに入れ替わる）
	float twinkle = Hash(cellId + floor(time * 4.0f) + _Seed * 13.0f);
	color += colorB * step(0.985f, twinkle) * 0.8f;
	return color;
}

// 警告の縞（斜めの帯が流れる。工事現場の黄黒の縞と同じ読み方）
float3 WarningPattern(float2 cellId, float time)
{
	float stripe = frac((cellId.x + cellId.y) / 10.0f - time * 1.5f);
	return lerp(_WarningColor.rgb * 0.15f, _WarningColor.rgb * 1.3f, step(0.5f, stripe));
}

// 液晶の画素の形（RGB の縦の帯と、画素のすき間）。遠くて細かすぎるときは模様を消してちらつきを防ぐ
float3 SubpixelMask(float2 cell)
{
	float2 cellUv = frac(cell);
	float2 footprint = fwidth(cell);	// 1 画素が画面上で何ドットか（の逆数）
	float detail = saturate(1.5f - max(footprint.x, footprint.y) * 3.0f) * _SubpixelStrength;

	// R・G・B の帯（それぞれ画素の 1/3 の幅）
	float stripe = cellUv.x * 3.0f;
	float3 mask = float3(
		saturate(1.0f - abs(stripe - 0.5f) * 1.6f),
		saturate(1.0f - abs(stripe - 1.5f) * 1.6f),
		saturate(1.0f - abs(stripe - 2.5f) * 1.6f));
	mask *= 2.2f;

	// 画素のすき間（縦横のふち）
	float2 gap = smoothstep(0.0f, 0.12f, cellUv) * smoothstep(0.0f, 0.12f, 1.0f - cellUv);
	mask *= gap.x * gap.y;

	return lerp(float3(1.0f, 1.0f, 1.0f), mask, detail);
}

// 枠（側面・底面）
float4 ShadeBezel(Varyings input, float3 normal)
{
	float3 color = _BezelColor.rgb * ComputeLighting(normal);

	// 側面の上のふちの LED（状態の色。消えているときは光らない）
	float3 ledColor = lerp(_IdleColorB.rgb, float3(1.0f, 0.3f, 0.15f), _Danger);
	ledColor = lerp(ledColor, _WarningColor.rgb, saturate(_Warning));
	float led = smoothstep(0.80f, 0.86f, input.uv.y) * (1.0f - smoothstep(0.90f, 0.94f, input.uv.y));
	if (abs(normal.y) < 0.5f)
	{
		color += ledColor * led * _Power * 1.5f;
	}
	return float4(color, 1.0f);
}

float4 main(Varyings input) : SV_TARGET0
{
	float3 normal = normalize(input.worldNormal);
	if (input.uv2.x < 0.5f)
	{
		return ShadeBezel(input, normal);
	}

	float time = _Time.x;
	float3 toCamera = normalize(_CameraPosition.xyz - input.worldPosition);

	// 画面の部分（ふちは枠）
	float2 screenUv = (input.uv - SCREEN_MARGIN) / (1.0f - SCREEN_MARGIN * 2.0f);
	float2 inside = step(0.0f, screenUv) * step(screenUv, 1.0f);
	float isScreen = inside.x * inside.y;

	// 映像の乱れ：行ごとに横へずらす
	float2 grid = max(_PixelGrid, 1.0f);
	float row = floor(screenUv.y * grid.y);
	float glitchShift = (Hash(float2(row, floor(time * 20.0f))) - 0.5f) * 0.25f * _Glitch * step(0.6f, Hash(float2(floor(row / 4.0f), floor(time * 12.0f))));
	float2 cell = (screenUv + float2(glitchShift, 0.0f)) * grid;
	float2 cellId = floor(cell);

	// 画素ごとの色（画素の中は同じ色。だから絵がドットになる）
	float3 pixel = IdlePattern(cellId, grid, time);
	float4 content = _MainTex.Sample(_MainTexSampler, float2((cellId.x + 0.5f) / grid.x, 1.0f - (cellId.y + 0.5f) / grid.y));
	pixel = lerp(pixel, content.rgb * 1.1f, saturate(_Content) * content.a);
	pixel = lerp(pixel, WarningPattern(cellId, time), saturate(_Warning));
	pixel = lerp(pixel, _FlashColor.rgb * 1.5f, saturate(_Flash));

	// 乱れているときは、ところどころの画素が別の色になる
	float noise = Hash(cellId + floor(time * 30.0f));
	pixel = lerp(pixel, float3(noise, Hash(cellId.yx + noise), 1.0f - noise), step(1.0f - _Glitch * 0.25f, noise));

	// 電源：消えるときは上下から中央の線に向かって閉じる（ブラウン管の消え方を液晶風に）
	float power = saturate(_Power);
	float openHeight = power * power;
	float visible = step(abs(screenUv.y - 0.5f) * 2.0f, openHeight + 0.01f);
	float3 emission = pixel * SubpixelMask(cell) * _Brightness * power * visible * isScreen;

	// 斜めから見ると暗く、少し青みがかる（液晶の視野角）
	float facing = saturate(dot(normal, toCamera));
	emission *= lerp(0.45f, 1.0f, sqrt(facing));
	emission.b *= lerp(1.15f, 1.0f, facing);

	// ガラスの映り込み（空の色の映り込み ＋ ライトのハイライト）
	float fresnel = 0.04f + 0.96f * pow(1.0f - facing, 5.0f);
	float3 reflected = reflect(-toCamera, normal);
	float3 sky = lerp(float3(0.02f, 0.03f, 0.06f), float3(0.35f, 0.45f, 0.6f), saturate(reflected.y * 0.5f + 0.5f));
	float3 halfVector = normalize(toCamera - _LightDirection.xyz);
	float specular = pow(saturate(dot(normal, halfVector)), 256.0f);
	float3 glass = (sky * fresnel + _LightColor.rgb * specular * 0.6f) * _Reflection;

	// 画面の外（ふち）は枠の色
	float3 bezel = _BezelColor.rgb * ComputeLighting(normal);
	float3 color = lerp(bezel, float3(0.01f, 0.012f, 0.018f), isScreen) + emission + glass;
	return float4(color, 1.0f);
}
