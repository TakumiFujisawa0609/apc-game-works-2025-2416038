// ポストエフェクトの頂点シェーダー（全部のポストエフェクトで共通）
//   画面全体を覆う四角形。Graphics::Blit が送る頂点はすでにクリップ空間の座標なので、そのまま渡す。
#include "PostEffectCommon.hlsli"

PostEffectVaryings main(VertexInput input)
{
	PostEffectVaryings output;
	output.position = float4(input.position.xy, 0.0f, 1.0f);
	output.uv = input.uv;
	return output;
}
