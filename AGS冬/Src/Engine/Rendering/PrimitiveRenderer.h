#pragma once

#include <memory>
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/Renderer.h"

// 描ける形
enum class PRIMITIVE_TYPE
{
	CUBE,		// 1×1×1 の立方体
	SPHERE,		// 直径 1 の球
	CAPSULE,	// 高さ 2・直径 1 のカプセル（Y 軸向き）
};

// プリミティブ（立方体・球・カプセル）を描く（Unity の「3D Object > Cube / Sphere / Capsule」相当）
// ステージの仮置きやデバッグ用。ファイルから読み込むモデルは MeshRenderer を使う。
// 大きさは Transform のスケールで変える。陰影は Standard シェーダー（Src/Engine/Shader/StandardPS.hlsl）で付ける。
// GetMaterial() でシェーダーや値を差し替えられる。
class PrimitiveRenderer : public Renderer
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="type">形</param>
	/// <param name="color">色</param>
	explicit PrimitiveRenderer(PRIMITIVE_TYPE type = PRIMITIVE_TYPE::CUBE, const Color& color = Color(0.8f, 0.8f, 0.8f));
	~PrimitiveRenderer() override;

	const char* GetTypeName() const override;
	Bounds GetBounds() const override;
	void CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue) override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 形
	/// </summary>
	/// <returns>形</returns>
	PRIMITIVE_TYPE GetPrimitiveType() const;

	/// <summary>
	/// 形を設定する
	/// </summary>
	/// <param name="type">形</param>
	void SetPrimitiveType(PRIMITIVE_TYPE type);

	/// <summary>
	/// 色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

	/// <summary>
	/// 色を設定する（マテリアルの _BaseColor。不透明度が 1 未満なら半透明で、不透明なものの後に描く）
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 立方体の上面を市松模様にする（地面などで動きが分かりやすくなる。Standard シェーダーの _CheckerColor / _CheckerTiles）
	/// </summary>
	/// <param name="secondColor">2 色目</param>
	/// <param name="tileSize">1 マスの大きさ（ワールド）</param>
	void SetChecker(const Color& secondColor, float tileSize);

	/// <summary>
	/// マテリアル（シェーダーや値を変えたいとき用）
	/// </summary>
	/// <returns>マテリアル（シェーダーや値を変えたいとき用）</returns>
	Material& GetMaterial();

	/// <summary>
	/// マテリアル
	/// </summary>
	/// <returns>マテリアル</returns>
	const Material& GetMaterial() const;

private:
	// 市松模様の 1 辺あたりの最大マス数
	static constexpr int MAX_CHECKER_TILES = 128;

	// 市松模様の 2 色目の名前（Standard シェーダー）
	static constexpr const char* CHECKER_COLOR = "_CheckerColor";

	// 市松模様のマス数の名前（Standard シェーダー。0 なら模様なし）
	static constexpr const char* CHECKER_TILES = "_CheckerTiles";

	// カプセルの形が変わったとみなす差
	static constexpr float CAPSULE_SIZE_EPSILON = 0.0001f;

	/// <summary>
	/// 市松模様のマス数をマテリアルに入れる
	/// </summary>
	/// <param name="scale">立方体の大きさ（ワールド）</param>
	void UpdateChecker(const Vector3& scale);

	/// <summary>
	/// この大きさのカプセルのメッシュ（大きさが変わったときだけ作り直す）
	/// </summary>
	/// <param name="radius">半径</param>
	/// <param name="halfHeight">中心から半球の中心までの距離</param>
	/// <returns>この大きさのカプセルのメッシュ（大きさが変わったときだけ作り直す）</returns>
	const Mesh& GetCapsuleMesh(float radius, float halfHeight);

	PRIMITIVE_TYPE type_ = PRIMITIVE_TYPE::CUBE;
	Color color_;
	bool isCheckered_ = false;
	Color checkerColor_ = Color(1.0f, 1.0f, 1.0f, 1.0f);
	float checkerTileSize_ = 1.0f;
	Material material_;

	std::unique_ptr<Mesh> capsuleMesh_;
	float capsuleRadius_ = -1.0f;
	float capsuleHalfHeight_ = -1.0f;
};
