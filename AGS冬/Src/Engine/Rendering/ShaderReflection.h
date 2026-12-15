#pragma once

#include <string>
#include <vector>
#include "Engine/Rendering/ShaderProperty.h"
#include "Engine/Rendering/ShaderTextureSlot.h"

// ビルドで作ったシェーダーのファイル（.vso / .pso）を読み、中身（プロパティ・テクスチャ）を調べる
// Windows に入っている D3DCompiler（d3dcompiler_47.dll）のリフレクションを使う。DxLib には依存しない。
class ShaderReflection
{
public:
	/// <summary>
	/// ファイルを丸ごと読む
	/// </summary>
	/// <param name="path">パス（UTF-8）</param>
	/// <param name="outBytes">読んだ中身</param>
	/// <returns>読めたら true</returns>
	static bool ReadFile(const std::string& path, std::vector<unsigned char>& outBytes);

	/// <summary>
	/// シェーダーの中身を調べる（同じ名前のものは足さない。頂点・ピクセルの両方を順に渡してよい）
	/// </summary>
	/// <param name="bytecode">コンパイル済みのシェーダー</param>
	/// <param name="bufferName">値を調べる定数バッファの名前</param>
	/// <param name="outProperties">定数バッファの変数（float〜float4）を足す先</param>
	/// <param name="outTextures">使うテクスチャを足す先</param>
	/// <param name="outBufferSize">定数バッファの大きさ（今の値より大きければ書き換える）</param>
	/// <returns>調べられたら true</returns>
	static bool Reflect(
		const std::vector<unsigned char>& bytecode,
		const std::string& bufferName,
		std::vector<ShaderProperty>& outProperties,
		std::vector<ShaderTextureSlot>& outTextures,
		int& outBufferSize);
};
