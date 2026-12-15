// 3D の頂点シェーダー（既定）
//   「名前VS」の頂点シェーダーが無いシェーダーは、これを使う（Shader::Find("Standard") → MeshVS + StandardPS）。
//   頂点を変えたいとき（揺らす・膨らませるなど）は「名前VS.hlsl」を作り、出力を Varyings にそろえる。
#include "Common.hlsli"

Varyings main(VertexInput input)
{
	return TransformVertex(input);
}
