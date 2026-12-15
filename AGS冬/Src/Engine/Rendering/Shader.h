#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "Engine/Rendering/ConstantBuffer.h"
#include "Engine/Rendering/ShaderProperty.h"
#include "Engine/Rendering/ShaderTextureSlot.h"

// 頂点シェーダー＋ピクセルシェーダーの組（Unity の Shader 相当）
//
// HLSL は Src/Engine/Shader（ゲーム固有のものは Src/Game/Shader）に書き、Visual Studio のビルドでコンパイルする。
// 名前が「〜VS.hlsl」のものは頂点シェーダー（Resource/Shader/〜VS.vso）、
// 「〜PS.hlsl」のものはピクセルシェーダー（Resource/Shader/〜PS.pso）になる。ポストエフェクトは PostEffect フォルダに出る。
// 実行時はこの .vso / .pso を読む（HLSL のソースは使わない）。
//
// 「名前VS」が無いときは、既定の頂点シェーダー（3D なら MeshVS、ポストエフェクトなら PostEffectVS）を使う。
// 定数バッファは次のスロットを使う（Common.hlsli に書いてある）：
//   b4 FrameBuffer    … カメラ・ライト・時間（Graphics が 1 フレームに 1 回入れる）
//   b5 ObjectBuffer   … 物体の行列（Graphics が描くたびに入れる）
//   b6 MaterialBuffer … シェーダーごとの値（Material がプロパティから入れる。中身はリフレクションで調べる）
// 描くときの設定（半透明・両面など）はシェーダーではなく Material が持つ。
class Shader
{
public:
	// コンパイルしたシェーダーを置くフォルダ（作業フォルダ Game/ からの相対パス）
	static constexpr const char* DIRECTORY = "Resource/Shader/";

	// ポストエフェクトのシェーダーを置くフォルダ（DIRECTORY の中）
	static constexpr const char* POST_EFFECT_FOLDER = "PostEffect/";

	// 頂点シェーダーのファイルの拡張子
	static constexpr const char* VERTEX_EXTENSION = ".vso";

	// ピクセルシェーダーのファイルの拡張子
	static constexpr const char* PIXEL_EXTENSION = ".pso";

	// 頂点シェーダーのファイル名の終わり
	static constexpr const char* VERTEX_SUFFIX = "VS";

	// ピクセルシェーダーのファイル名の終わり
	static constexpr const char* PIXEL_SUFFIX = "PS";

	// 3D の既定の頂点シェーダー
	static constexpr const char* MESH_VERTEX_SHADER = "MeshVS";

	// ポストエフェクトの既定の頂点シェーダー
	static constexpr const char* POST_EFFECT_VERTEX_SHADER = "PostEffectVS";

	// 光が当たる、ふつうのシェーダー
	static constexpr const char* STANDARD = "Standard";

	// 光の影響を受けないシェーダー
	static constexpr const char* UNLIT = "Unlit";

	// 3D 空間の画像（SpriteRenderer）のシェーダー
	static constexpr const char* SPRITE = "Sprite";

	// 画像をそのまま写すポストエフェクト
	static constexpr const char* BLIT = "Blit";

	// エラー用のピクセルシェーダー（マゼンタ一色）
	static constexpr const char* ERROR_PIXEL_SHADER = "ErrorPS";

	// マテリアルの値を入れる定数バッファの名前
	static constexpr const char* MATERIAL_BUFFER_NAME = "MaterialBuffer";

	// ファイルが変わったかを調べる間隔（秒）
	static constexpr float RELOAD_CHECK_INTERVAL = 0.5f;

	~Shader();

	Shader(const Shader&) = delete;
	Shader& operator=(const Shader&) = delete;

	/// <summary>
	/// 3D のシェーダーを取得する（初めてならファイルを読む。Unity の Shader.Find 相当）
	/// 「名前PS.pso」と「名前VS.vso」（無ければ MeshVS.vso）を使う。
	/// 読めなくても nullptr は返さない（エラー用のマゼンタで描かれ、ビルドし直せば読み直される）。
	/// </summary>
	/// <param name="name">名前（例 "Standard"）</param>
	/// <returns>シェーダー</returns>
	static Shader* Find(const std::string& name);

	/// <summary>
	/// ポストエフェクトのシェーダーを取得する
	/// 「PostEffect/名前PS.pso」と「PostEffect/名前VS.vso」（無ければ PostEffectVS.vso）を使う。
	/// </summary>
	/// <param name="name">名前（例 "Vignette"）</param>
	/// <returns>シェーダー</returns>
	static Shader* FindPostEffect(const std::string& name);

	/// <summary>
	/// 読み込みに失敗したときに代わりに使うシェーダー（マゼンタ一色）
	/// </summary>
	/// <returns>シェーダー（ErrorPS.pso も無ければ IsValid() が false）</returns>
	static Shader* GetErrorShader();

	/// <summary>
	/// 前回から書き換わったファイルのシェーダーを読み直す（RELOAD_CHECK_INTERVAL ごとに調べる）
	/// </summary>
	/// <returns>読み直した数</returns>
	static int ReloadChanged();

	/// <summary>
	/// 全部のシェーダーを読み直す
	/// </summary>
	static void ReloadAll();

	/// <summary>
	/// 全部のシェーダーを消す（Application が終了時に呼ぶ）
	/// </summary>
	static void UnloadAll();

	/// <summary>
	/// 読み込んだシェーダーの一覧
	/// </summary>
	/// <returns>シェーダー（3D → ポストエフェクト、それぞれ名前順）</returns>
	static std::vector<Shader*> GetAll();

	/// <summary>
	/// 使える 3D のシェーダーの名前を探す（Resource/Shader の「〜PS.pso」。インスペクタで選ぶとき用）
	/// </summary>
	/// <returns>名前（Find に渡せる形。名前順）</returns>
	static std::vector<std::string> FindShaderNames();

	/// <summary>
	/// 使えるポストエフェクトのシェーダーの名前を探す（Resource/Shader/PostEffect の「〜PS.pso」）
	/// </summary>
	/// <returns>名前（FindPostEffect に渡せる形。名前順）</returns>
	static std::vector<std::string> FindPostEffectNames();

	/// <summary>
	/// ファイルを読み直す。失敗したら前のものを使い続ける
	/// </summary>
	/// <returns>成功したら true</returns>
	bool Reload();

	/// <summary>
	/// 名前（Find / FindPostEffect に渡したもの）
	/// </summary>
	/// <returns>名前</returns>
	const std::string& GetName() const;

	/// <summary>
	/// ポストエフェクトのシェーダーか
	/// </summary>
	/// <returns>FindPostEffect で作ったものなら true</returns>
	bool IsPostEffect() const;

	/// <summary>
	/// 頂点シェーダーのファイルのパス
	/// </summary>
	/// <returns>パス</returns>
	const std::string& GetVertexPath() const;

	/// <summary>
	/// ピクセルシェーダーのファイルのパス
	/// </summary>
	/// <returns>パス</returns>
	const std::string& GetPixelPath() const;

	/// <summary>
	/// 使えるシェーダーを持っているか
	/// </summary>
	/// <returns>一度も読み込みに成功していなければ false</returns>
	bool IsValid() const;

	/// <summary>
	/// 最後の読み込みが失敗したか
	/// </summary>
	/// <returns>失敗したら true</returns>
	bool HasError() const;

	/// <summary>
	/// 最後の読み込みのエラーの説明
	/// </summary>
	/// <returns>説明（成功していれば空）</returns>
	const std::string& GetErrorMessage() const;

	/// <summary>
	/// シェーダーごとの番号（描画の並べ替えで、同じシェーダーをまとめて描くのに使う）
	/// </summary>
	/// <returns>番号（1 から）</returns>
	int GetId() const;

	/// <summary>
	/// 読み込みに成功するたびに増える番号（読み直しに気づくため）
	/// </summary>
	/// <returns>番号</returns>
	int GetVersion() const;

	/// <summary>
	/// DxLib の頂点シェーダーハンドル
	/// </summary>
	/// <returns>ハンドル（無ければ -1）</returns>
	int GetVertexShaderHandle() const;

	/// <summary>
	/// DxLib のピクセルシェーダーハンドル
	/// </summary>
	/// <returns>ハンドル（無ければ -1）</returns>
	int GetPixelShaderHandle() const;

	/// <summary>
	/// MaterialBuffer の値の一覧
	/// </summary>
	/// <returns>値の一覧（定数バッファの中の位置の順）</returns>
	const std::vector<ShaderProperty>& GetProperties() const;

	/// <summary>
	/// 名前で値を探す
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>見つからなければ nullptr</returns>
	const ShaderProperty* FindProperty(const std::string& name) const;

	/// <summary>
	/// 使うテクスチャの一覧
	/// </summary>
	/// <returns>テクスチャの一覧（番号順）</returns>
	const std::vector<ShaderTextureSlot>& GetTextureSlots() const;

	/// <summary>
	/// 名前でテクスチャの番号を探す
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>見つからなければ -1</returns>
	int FindTextureSlot(const std::string& name) const;

	/// <summary>
	/// MaterialBuffer 用の定数バッファ
	/// </summary>
	/// <returns>定数バッファ（MaterialBuffer が無ければ作られていない）</returns>
	const ConstantBuffer& GetMaterialBuffer() const;

private:
	/// <summary>
	/// 作る（Find / FindPostEffect / GetErrorShader から呼ぶ）
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="isPostEffect">ポストエフェクトか</param>
	/// <param name="vertexPath">頂点シェーダーのファイルのパス</param>
	/// <param name="pixelPath">ピクセルシェーダーのファイルのパス</param>
	Shader(const std::string& name, bool isPostEffect, const std::string& vertexPath, const std::string& pixelPath);

	/// <summary>
	/// 名前からシェーダーを探す（無ければ作って読む）
	/// </summary>
	/// <param name="name">名前</param>
	/// <param name="isPostEffect">ポストエフェクトか</param>
	/// <returns>シェーダー</returns>
	static Shader* FindOrLoad(const std::string& name, bool isPostEffect);

	/// <summary>
	/// フォルダの中の「〜PS.pso」の名前を探す
	/// </summary>
	/// <param name="folder">フォルダ（DIRECTORY の中。空なら DIRECTORY そのもの）</param>
	/// <returns>名前（PS と拡張子を除いたもの。名前順）</returns>
	static std::vector<std::string> FindPixelShaderNames(const std::string& folder);

	/// <summary>
	/// 監視しているファイルの今の更新時刻を覚える
	/// </summary>
	void WatchFiles();

	/// <summary>
	/// 監視しているファイルが書き換わったか
	/// </summary>
	/// <returns>書き換わっていたら true</returns>
	bool IsModified() const;

	/// <summary>
	/// DxLib のシェーダーハンドルを消す
	/// </summary>
	void ReleaseHandles();

	static std::map<std::string, std::unique_ptr<Shader>> shaders_;
	static std::unique_ptr<Shader> errorShader_;
	static float lastCheckTime_;
	static int nextId_;

	int id_ = 0;
	std::string name_;
	bool isPostEffect_ = false;
	std::string vertexPath_;
	std::string pixelPath_;
	int vertexShader_ = -1;
	int pixelShader_ = -1;
	bool hasError_ = false;
	std::string errorMessage_;
	int version_ = 0;
	std::vector<ShaderProperty> properties_;
	std::vector<ShaderTextureSlot> textureSlots_;
	ConstantBuffer materialBuffer_;
	std::vector<std::pair<std::string, std::filesystem::file_time_type>> watchedFiles_;
};
