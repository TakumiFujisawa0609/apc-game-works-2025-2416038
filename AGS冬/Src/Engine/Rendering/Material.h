#pragma once

#include <array>
#include <map>
#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Color.h"
#include "Engine/Rendering/RenderState.h"

class Shader;

// シェーダーと、そのシェーダーに渡す値・テクスチャ・描くときの設定の組（Unity の Material 相当）
// 値は名前で設定する（シェーダーの MaterialBuffer の変数名。例 "_BaseColor"）。
// 設定していない値はシェーダーに書いた初期値になる。シェーダーを読み直しても設定した値は残る。
// 描くときの設定（半透明・両面・描画順など）はマテリアルが持つ（URP の Lit の Surface Type と同じ考え方）。
// コピーできる（Renderer ごとに別々の値を持たせるときはコピーして使う）。
class Material
{
public:
	// 基本色の名前（Standard / Unlit / Sprite シェーダーで使う）
	static constexpr const char* BASE_COLOR = "_BaseColor";

	// メインのテクスチャの名前（ポストエフェクトでは元の画像が入る）
	static constexpr const char* MAIN_TEXTURE = "_MainTex";

	Material();

	/// <summary>
	/// シェーダーを指定して作る
	/// </summary>
	/// <param name="shader">シェーダー（nullptr ならエラー用のシェーダーで描く）</param>
	explicit Material(Shader* shader);

	/// <summary>
	/// 3D のシェーダーの名前を指定して作る
	/// </summary>
	/// <param name="shaderName">シェーダーの名前（Shader::Find で探す。例 "Standard"）</param>
	explicit Material(const std::string& shaderName);

	/// <summary>
	/// シェーダーを差し替える（設定した値・テクスチャ・描くときの設定は残る）
	/// </summary>
	/// <param name="shader">シェーダー</param>
	void SetShader(Shader* shader);

	/// <summary>
	/// シェーダー
	/// </summary>
	/// <returns>設定していなければ nullptr</returns>
	Shader* GetShader() const;

	/// <summary>
	/// 実際に描くのに使うシェーダー
	/// </summary>
	/// <returns>設定していないか、使えないときはエラー用</returns>
	const Shader* GetActiveShader() const;

	/// <summary>
	/// 描くときの設定
	/// </summary>
	/// <returns>設定</returns>
	const RenderState& GetRenderState() const;

	/// <summary>
	/// 描くときの設定をまとめて変える
	/// </summary>
	/// <param name="renderState">設定</param>
	void SetRenderState(const RenderState& renderState);

	/// <summary>
	/// 不透明か半透明かを切り替える（ブレンド・Z 書き込み・描画順をまとめて変える）
	/// </summary>
	/// <param name="isTransparent">半透明にするなら true</param>
	void SetTransparent(bool isTransparent);

	/// <summary>
	/// 色の混ぜ方を変える
	/// </summary>
	/// <param name="blendMode">混ぜ方</param>
	void SetBlendMode(BLEND_MODE blendMode);

	/// <summary>
	/// 面の向きで消すかを変える
	/// </summary>
	/// <param name="cullMode">消し方</param>
	void SetCullMode(CULL_MODE cullMode);

	/// <summary>
	/// Z バッファに書き込むかを変える
	/// </summary>
	/// <param name="isZWrite">書き込むなら true</param>
	void SetZWrite(bool isZWrite);

	/// <summary>
	/// Z バッファで隠れるかを変える
	/// </summary>
	/// <param name="isZTest">隠れるなら true</param>
	void SetZTest(bool isZTest);

	/// <summary>
	/// テクスチャの端の扱いを変える
	/// </summary>
	/// <param name="wrapMode">扱い</param>
	void SetWrapMode(TEXTURE_WRAP_MODE wrapMode);

	/// <summary>
	/// 描画順を変える
	/// </summary>
	/// <param name="renderQueue">描画順（小さいほど先。2000 不透明、3000 半透明）</param>
	void SetRenderQueue(int renderQueue);

	/// <summary>
	/// float の値を設定する
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="value">値</param>
	void SetFloat(const std::string& name, float value);

	/// <summary>
	/// float の値
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>値（設定していなければシェーダーの初期値）</returns>
	float GetFloat(const std::string& name) const;

	/// <summary>
	/// 色を設定する
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="color">色</param>
	void SetColor(const std::string& name, const Color& color);

	/// <summary>
	/// 色
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>色（設定していなければシェーダーの初期値）</returns>
	Color GetColor(const std::string& name) const;

	/// <summary>
	/// float2〜float4 の値を設定する
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="x">x</param>
	/// <param name="y">y</param>
	/// <param name="z">z</param>
	/// <param name="w">w</param>
	void SetVector(const std::string& name, float x, float y, float z = 0.0f, float w = 0.0f);

	/// <summary>
	/// float2〜float4 の値
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>値（設定していなければシェーダーの初期値）</returns>
	std::array<float, 4> GetVector(const std::string& name) const;

	/// <summary>
	/// テクスチャを設定する
	/// </summary>
	/// <param name="name">名前（HLSL の Texture2D の変数名）</param>
	/// <param name="graphHandle">DxLib のグラフィックハンドル（-1 で外す。外すと白で描く）</param>
	void SetTexture(const std::string& name, int graphHandle);

	/// <summary>
	/// テクスチャ
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>グラフィックハンドル（設定していなければ -1）</returns>
	int GetTexture(const std::string& name) const;

	/// <summary>
	/// シェーダーにその名前の値があるか
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>あれば true</returns>
	bool HasProperty(const std::string& name) const;

	/// <summary>
	/// GPU にシェーダー・値・テクスチャを設定する（Graphics が描く直前に呼ぶ）
	/// </summary>
	/// <returns>セットしたテクスチャの最大の番号 + 1（後で外すため）</returns>
	int Apply() const;

	/// <summary>
	/// インスペクタに表示する（値をその場で編集できる）
	/// </summary>
	/// <param name="label">見出し</param>
	void DrawInspector(const char* label);

private:
	/// <summary>
	/// 値
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>値（設定していなければシェーダーの初期値）</returns>
	std::array<float, 4> GetValue(const std::string& name) const;

	Shader* shader_ = nullptr;
	std::map<std::string, std::array<float, 4>> values_;
	std::map<std::string, int> textures_;
	RenderState renderState_;
};
