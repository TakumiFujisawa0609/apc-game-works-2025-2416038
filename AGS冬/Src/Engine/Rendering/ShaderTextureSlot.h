#pragma once

#include <string>

// シェーダーが使うテクスチャ 1 枚（HLSL の Texture2D 変数）
// シェーダーをコンパイルしたときにリフレクションで調べる。
struct ShaderTextureSlot
{
	// 名前（HLSL の変数名。例 "_MainTex"）
	std::string name;

	// 番号（register(t0) なら 0。SetUseTextureToShader の番号になる）
	int slot = 0;
};
