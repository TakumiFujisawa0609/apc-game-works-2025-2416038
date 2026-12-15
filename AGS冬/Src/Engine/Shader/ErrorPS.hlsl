// エラー用のシェーダー（マゼンタ一色）
//   シェーダーのファイルが見つからない・読めないときに代わりに使う
#include "Common.hlsli"

float4 main(Varyings input) : SV_TARGET0
{
	return float4(1.0f, 0.0f, 1.0f, 1.0f);
}
