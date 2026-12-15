#pragma once

#include <string>
#include <vector>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Renderer.h"

class Mesh;
class Model;

// ファイルから読み込んだモデルを描く（Unity の MeshFilter + MeshRenderer 相当）
// DxLib が読めるモデル（mv1 / x / mqo / pmx / fbx など）を Transform の位置・回転・スケールで描く。
// モデルのマテリアルごとに Material を 1 つ持ち、既定では Standard シェーダーで描く（色とテクスチャはモデルのもの）。
// GetMaterial() / SetShader() で自作のシェーダーに差し替えられる。
// モデル（頂点・三角形）は Resources で共有する。同じ GameObject に Animator があれば、アニメーションさせた形を描く。
class MeshRenderer : public Renderer
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="modelPath">モデルのパス（空なら後で SetModel する）</param>
	explicit MeshRenderer(const std::string& modelPath = "");
	~MeshRenderer() override;

	const char* GetTypeName() const override;
	Bounds GetBounds() const override;
	void CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue) override;
	void OnInspectorGUI() override;

	/// <summary>
	/// モデルを読み込んで差し替える（マテリアルは作り直す）
	/// </summary>
	/// <param name="modelPath">モデルのパス（Game/ からの相対パス）</param>
	/// <returns>読み込めたら true</returns>
	bool SetModel(const std::string& modelPath);

	/// <summary>
	/// モデルのパス
	/// </summary>
	/// <returns>モデルのパス</returns>
	const std::string& GetModelPath() const;

	/// <summary>
	/// モデルを持っているか
	/// </summary>
	/// <returns>モデルを持っているなら true</returns>
	bool HasModel() const;

	/// <summary>
	/// モデル（無ければ nullptr）
	/// </summary>
	/// <returns>モデル（無ければ nullptr）</returns>
	const Model* GetModel() const;

	/// <summary>
	/// 色を設定する（モデルの色に掛ける。不透明度が 1 未満なら半透明で、不透明なものの後に描く）
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

	/// <summary>
	/// 読み込み時の拡大率（Unity のモデルの Scale Factor 相当。cm 単位のモデルなら 0.01）
	/// </summary>
	/// <param name="importScale">拡大率</param>
	void SetImportScale(float importScale);

	/// <summary>
	/// 読み込み時の拡大率
	/// </summary>
	/// <returns>読み込み時の拡大率</returns>
	float GetImportScale() const;

	/// <summary>
	/// 読み込み時の回転（モデルの向きを Transform の前方向 +Z に合わせる。DxLib のキャラは 180 度回すことが多い）
	/// </summary>
	/// <param name="eulerAngles">回転（度）</param>
	void SetImportRotation(const Vector3& eulerAngles);

	/// <summary>
	/// 読み込み時の回転（度）
	/// </summary>
	/// <returns>読み込み時の回転（度）</returns>
	Vector3 GetImportRotation() const;

	/// <summary>
	/// マテリアルの数（モデルのマテリアルの数）
	/// </summary>
	/// <returns>マテリアルの数（モデルのマテリアルの数）</returns>
	int GetMaterialCount() const;

	/// <summary>
	/// マテリアル（シェーダーや値を変えたいとき用）
	/// </summary>
	/// <param name="index">番号（範囲外なら最後のもの）</param>
	/// <returns>マテリアル（シェーダーや値を変えたいとき用）</returns>
	Material& GetMaterial(int index = 0);

	/// <summary>
	/// 全部のマテリアルのシェーダーを差し替える
	/// </summary>
	/// <param name="shaderName">シェーダーの名前（Shader::Find で探す。例 "Toon"）</param>
	void SetShader(const std::string& shaderName);

private:
	/// <summary>
	/// モデル座標 → ワールドの 3 軸と位置を求める（読み込み時の拡大率・回転込み）
	/// </summary>
	/// <param name="outAxes">変換後の X・Y・Z 軸</param>
	/// <param name="outPosition">位置</param>
	void ComputeAxes(Vector3 (&outAxes)[3], Vector3& outPosition) const;

	/// <summary>
	/// 描くメッシュ（Animator が付いていれば動いた後の形）
	/// </summary>
	/// <returns>メッシュ（モデルが無ければ nullptr）</returns>
	const Mesh* GetDrawMesh() const;

	/// <summary>
	/// モデルの色 × 色をマテリアルに入れ、半透明かどうかを反映する
	/// </summary>
	void ApplyColor();

	std::string modelPath_;
	const Model* model_ = nullptr;
	std::vector<Material> materials_;
	Color color_ = Color(1.0f, 1.0f, 1.0f, 1.0f);
	float importScale_ = 1.0f;
	Vector3 importEulerAngles_;

#ifdef USE_DEBUG_TOOLS
	// インスペクタで編集中のパス
	char editingPath_[256] = {};
#endif
};
