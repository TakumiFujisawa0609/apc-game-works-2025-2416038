// 3D のシェーダーで使う定義
// 定数バッファの並びは Graphics.cpp の FrameData / ObjectData と同じにすること。
// 行列は DxLib と同じ「行ベクトル × 行列」（mul(ベクトル, 行列)）で使う。
#ifndef COMMON_HLSLI
#define COMMON_HLSLI

// b4: カメラ・ライト・時間（1 フレームに 1 回 Graphics::SetupFrame が入れる）
cbuffer FrameBuffer : register(b4)
{
	row_major float4x4 _ViewMatrix;
	row_major float4x4 _ProjectionMatrix;
	row_major float4x4 _ViewProjectionMatrix;
	float4 _CameraPosition;		// xyz: カメラの位置
	float4 _LightDirection;		// xyz: 光の進む向き（メインライトの前方向）
	float4 _LightColor;			// rgb: 光の色 × 強さ
	float4 _AmbientColor;		// rgb: 環境光
	float4 _Time;				// x: 経過時間 y: deltaTime z: timeScale の影響を受けない経過時間
	float4 _ScreenSize;			// xy: 描画先の大きさ zw: 1 / 大きさ
};

// b5: 物体ごとの値（描くたびに Graphics が入れる）
cbuffer ObjectBuffer : register(b5)
{
	row_major float4x4 _ObjectToWorld;	// モデルの座標 → ワールド
	row_major float4x4 _NormalMatrix;	// 法線用（逆行列の転置）
	float4 _MainTex_TexelSize;			// Blit のとき: x: 1 / 幅 y: 1 / 高さ z: 幅 w: 高さ
};

// b6: マテリアルの値（シェーダーごとに cbuffer MaterialBuffer : register(b6) として書く）

// 頂点の入力（DxLib の VERTEX3DSHADER と同じ並び。使わない要素も書いておく）
struct VertexInput
{
	float3 position : POSITION0;
	float4 subPosition : POSITION1;
	float3 normal : NORMAL0;
	float3 tangent : TANGENT0;
	float3 binormal : BINORMAL0;
	float4 color : COLOR0;
	float4 specular : COLOR1;
	float2 uv : TEXCOORD0;
	float2 uv2 : TEXCOORD1;
};

// 頂点シェーダーからピクセルシェーダーへ渡す値（MeshVS の出力。ピクセルシェーダーの入力はこれにそろえる）
struct Varyings
{
	float4 position : SV_POSITION;
	float3 worldPosition : TEXCOORD0;
	float3 worldNormal : TEXCOORD1;
	float2 uv : TEXCOORD2;
	float2 uv2 : TEXCOORD3;
	float4 color : COLOR0;
};

// モデルの座標 → ワールドの座標
float3 ObjectToWorldPosition(float3 position)
{
	return mul(float4(position, 1.0f), _ObjectToWorld).xyz;
}

// ワールドの座標 → クリップ空間（頂点シェーダーの出力）
float4 WorldToClipPosition(float3 position)
{
	return mul(float4(position, 1.0f), _ViewProjectionMatrix);
}

// モデルの法線 → ワールドの法線（拡大率が軸ごとに違っても正しい向きになる）
float3 ObjectToWorldNormal(float3 normal)
{
	return normalize(mul(normal, (float3x3)_NormalMatrix));
}

// ふつうの頂点の変換（MeshVS がこれを使う。自分で頂点シェーダーを書くときの土台にもなる）
Varyings TransformVertex(VertexInput input)
{
	Varyings output;
	output.worldPosition = ObjectToWorldPosition(input.position);
	output.position = WorldToClipPosition(output.worldPosition);
	output.worldNormal = ObjectToWorldNormal(input.normal);
	output.uv = input.uv;
	output.uv2 = input.uv2;
	output.color = input.color;
	return output;
}

// ランバート（光の向きと面の向きが近いほど明るい）＋ 環境光
float3 ComputeLighting(float3 worldNormal)
{
	float lambert = saturate(dot(worldNormal, -_LightDirection.xyz));
	return _AmbientColor.rgb + _LightColor.rgb * lambert;
}

// 明るさ（人の目の感じ方に合わせた重み）
float Luminance(float3 color)
{
	return dot(color, float3(0.2126f, 0.7152f, 0.0722f));
}

#endif
