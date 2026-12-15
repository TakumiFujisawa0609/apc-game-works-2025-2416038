// 画像をそのまま写す（Graphics::Blit の既定）
#include "PostEffectCommon.hlsli"

float4 main(PostEffectVaryings input) : SV_TARGET0
{
	return SampleSource(input.uv);
}
