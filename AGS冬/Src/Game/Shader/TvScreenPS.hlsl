// ブラウン管テレビの画面（TV.mv1 の画面のマテリアル「Space_Key」に使う）
//   映す画像（_MainTex）を、ブラウン管らしく見せる：
//   ・画面のふくらみ（ふちが丸く曲がり、四隅が暗い）
//   ・走査線と、RGB の縦じま（アパーチャーグリル）
//   ・色のにじみ（赤と青が少しずれる）、ゆっくり流れる明るい帯、細かいちらつき
//   ・砂嵐（_Static）：チャンネルを変えるときに乱れる
//   ・電源の入り切り（_Power）：切ると縦につぶれて横線になり、最後は点になって消える
//   ・残り時間のバー（_Timer）：クイズで「あと何秒」を見せる
//   自分で光る（ライトの影響を受けない）。明るさを 1 より上げると Bloom で光がにじむ。
#include "Common.hlsli"

cbuffer MaterialBuffer : register(b6)
{
	float4 _BaseColor = float4(1.0f, 1.0f, 1.0f, 1.0f);		// 画像にかける色
	float4 _TimerColor = float4(1.0f, 0.85f, 0.2f, 1.0f);	// 残り時間のバーの色
	float _Brightness = 1.25f;								// 明るさ
	float _Static = 0.0f;									// 砂嵐の強さ（0〜1）
	float _Power = 1.0f;									// 電源（0：消えている 〜 1：ついている）
	float _Timer = -1.0f;									// 残り時間の割合（0〜1。マイナスなら出さない）
	float _Curvature = 0.08f;								// 画面のふくらみ
	float _ScanlineStrength = 0.3f;							// 走査線の濃さ
	float _MaskStrength = 0.22f;							// RGB の縦じまの濃さ
	float _Seed = 0.0f;										// 乱れをずらす値
};

Texture2D _MainTex : register(t0);
SamplerState _MainTexSampler : register(s0);

// 走査線の本数（縦方向）と、RGB の縦じまの本数（横方向）
static const float SCANLINE_COUNT = 180.0f;
static const float MASK_COUNT = 240.0f;

// 残り時間のバーの位置（UV の下からの割合）と太さ
static const float TIMER_BOTTOM = 0.07f;
static const float TIMER_HEIGHT = 0.08f;
static const float TIMER_MARGIN = 0.08f;

/// <summary>
/// 0〜1 のばらばらな値（同じ入力なら同じ値）
/// </summary>
/// <param name="value">入力</param>
/// <returns>0〜1 の値</returns>
float Hash(float2 value)
{
	return frac(sin(dot(value, float2(12.9898f, 78.233f))) * 43758.5453f);
}

/// <summary>
/// 画像を、色のにじみ付きで読む
/// </summary>
/// <param name="uv">読む位置</param>
/// <param name="shift">赤と青をずらす量</param>
/// <returns>色</returns>
float3 SampleImage(float2 uv, float2 shift)
{
	float red = _MainTex.Sample(_MainTexSampler, uv + shift).r;
	float green = _MainTex.Sample(_MainTexSampler, uv).g;
	float blue = _MainTex.Sample(_MainTexSampler, uv - shift).b;
	return float3(red, green, blue) * _BaseColor.rgb;
}

float4 main(Varyings input) : SV_TARGET0
{
	// 画面のふくらみ：中心から離れるほど外へ押し出す（ふちの外は黒い枠）
	float2 centered = input.uv * 2.0f - 1.0f;
	centered *= 1.0f + _Curvature * dot(centered, centered);
	if (abs(centered.x) > 1.0f || abs(centered.y) > 1.0f)
	{
		return float4(0.0f, 0.0f, 0.0f, 1.0f);
	}

	// 電源：前半で縦につぶれ、後半で横線が縮んで点になる
	float power = saturate(_Power);
	float verticalOpen = max(saturate(power * 2.0f - 1.0f), 0.004f);
	float horizontalOpen = saturate(power * 2.0f);
	if (abs(centered.y) > verticalOpen || abs(centered.x) > horizontalOpen)
	{
		return float4(0.0f, 0.0f, 0.0f, 1.0f);
	}
	// つぶれるほど明るく（光が 1 本の線に集まる）
	float collapseGlow = 1.0f + (1.0f - verticalOpen) * 2.5f;
	centered.y /= verticalOpen;

	float2 uv = centered * 0.5f + 0.5f;
	float time = _Time.x;
	float noiseAmount = saturate(_Static);

	// 砂嵐のときは、行ごとに横へずれる（電波が乱れた感じ）
	float row = floor(uv.y * SCANLINE_COUNT);
	float tear = (Hash(float2(row, floor(time * 30.0f) + _Seed)) - 0.5f) * 0.08f * noiseAmount;
	uv.x += tear + sin(uv.y * 40.0f + time * 9.0f) * 0.003f * noiseAmount;

	float3 color = SampleImage(uv, float2(0.0025f + 0.006f * noiseAmount, 0.0f));

	// 砂嵐（白黒の細かい点）
	float grain = Hash(floor(uv * float2(MASK_COUNT, SCANLINE_COUNT)) + frac(time * 37.0f) * 91.0f + _Seed);
	color = lerp(color, grain.xxx * 0.9f, noiseAmount);

	// 残り時間のバー
	if (_Timer >= 0.0f)
	{
		float barTop = 1.0f - TIMER_BOTTOM - TIMER_HEIGHT;
		float inBar = step(barTop, uv.y) * step(uv.y, 1.0f - TIMER_BOTTOM) * step(TIMER_MARGIN, uv.x) * step(uv.x, 1.0f - TIMER_MARGIN);
		float filled = step((uv.x - TIMER_MARGIN) / (1.0f - TIMER_MARGIN * 2.0f), saturate(_Timer));
		// 残りが少ないと点滅する
		float blink = _Timer < 0.3f ? 0.6f + 0.4f * step(0.0f, sin(time * 18.0f)) : 1.0f;
		float3 barColor = lerp(float3(0.08f, 0.08f, 0.08f), _TimerColor.rgb * blink, filled);
		color = lerp(color, barColor, inBar);
	}

	// 走査線と RGB の縦じま
	float scan = 1.0f - _ScanlineStrength * (0.5f + 0.5f * cos(uv.y * SCANLINE_COUNT * 6.2831853f));
	float stripe = frac(uv.x * MASK_COUNT) * 3.0f;
	float3 mask = float3(step(stripe, 1.0f), step(1.0f, stripe) * step(stripe, 2.0f), step(2.0f, stripe));
	color *= scan * lerp(float3(1.0f, 1.0f, 1.0f), mask * 1.8f + 0.25f, _MaskStrength);

	// ゆっくり下へ流れる明るい帯と、細かいちらつき
	float band = 1.0f + 0.06f * smoothstep(0.85f, 1.0f, sin(uv.y * 3.0f - time * 1.3f));
	float flicker = 0.97f + 0.03f * sin(time * 61.0f + _Seed);

	// 四隅を暗く（ブラウン管のふち）
	float2 edge = input.uv * (1.0f - input.uv);
	float vignette = saturate(pow(saturate(edge.x * edge.y * 16.0f), 0.3f));

	color *= band * flicker * vignette * collapseGlow * _Brightness;
	return float4(color, 1.0f);
}
