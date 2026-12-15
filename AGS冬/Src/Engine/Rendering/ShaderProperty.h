#pragma once

#include <array>
#include <string>

// シェーダーのプロパティの種類
enum class SHADER_PROPERTY_TYPE
{
	SCALAR,		// float
	VECTOR4,	// float2 / float3 / float4
	COLOR,		// 名前に "Color" を含む float3 / float4（インスペクタで色として編集する）
};

// シェーダーの MaterialBuffer にある 1 つの値（Unity のシェーダーの Properties の 1 行相当）
// シェーダーを読み込んだときにリフレクションで調べる。
struct ShaderProperty
{
	// 名前（HLSL の変数名。例 "_BaseColor"）
	std::string name;

	// 種類
	SHADER_PROPERTY_TYPE type = SHADER_PROPERTY_TYPE::SCALAR;

	// 定数バッファの先頭からの位置（バイト）
	int offset = 0;

	// 要素の数（float なら 1、float4 なら 4）
	int componentCount = 1;

	// HLSL で書いた初期値（書いていなければ 0）
	std::array<float, 4> defaultValue = { 0.0f, 0.0f, 0.0f, 0.0f };
};
