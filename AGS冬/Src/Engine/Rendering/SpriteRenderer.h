#pragma once

#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector2.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Renderer.h"

// 画像を 3D 空間に板として描く（Unity の SpriteRenderer 相当）
// 板は Transform の XY 平面（前方向 +Z の反対側から見える向き）に置く。大きさは「画像のピクセル数 ÷ pixelsPerUnit × スケール」。
// ビルボードにすると常にカメラの方を向く。Sprite シェーダー（Src/Engine/Shader/SpritePS.hlsl）で描き、ライトの影響は受けない。
// 半透明として不透明なものの後に描く。GetMaterial() でシェーダーや値を差し替えられる。
class SpriteRenderer : public Renderer
{
public:
	// 既定の 1 ワールド単位あたりのピクセル数（Unity と同じ 100）
	static constexpr float DEFAULT_PIXELS_PER_UNIT = 100.0f;

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="texturePath">画像のパス（空なら後で SetTexture する）</param>
	/// <param name="pixelsPerUnit">1 ワールド単位あたりのピクセル数</param>
	explicit SpriteRenderer(const std::string& texturePath = "", float pixelsPerUnit = DEFAULT_PIXELS_PER_UNIT);

	const char* GetTypeName() const override;
	Bounds GetBounds() const override;
	void CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue) override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 画像を設定する
	/// </summary>
	/// <param name="texturePath">画像のパス（Game/ からの相対パス）</param>
	/// <returns>読み込めたら true</returns>
	bool SetTexture(const std::string& texturePath);

	/// <summary>
	/// 色を設定する（画像に掛ける）
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

	/// <summary>
	/// 常にカメラの方を向けるかを設定する
	/// </summary>
	/// <param name="isBillboard">向けるなら true</param>
	void SetBillboard(bool isBillboard);

	/// <summary>
	/// 基準点を設定する（板の中での位置。(0.5, 0.5) が中央、(0.5, 0) が下の中央）
	/// </summary>
	/// <param name="pivot">基準点</param>
	void SetPivot(const Vector2& pivot);

	/// <summary>
	/// 1 ワールド単位あたりのピクセル数を設定する
	/// </summary>
	/// <param name="pixelsPerUnit">ピクセル数</param>
	void SetPixelsPerUnit(float pixelsPerUnit);

	/// <summary>
	/// 左右を反転するかを設定する
	/// </summary>
	/// <param name="isFlipX">反転するなら true</param>
	void SetFlipX(bool isFlipX);

	/// <summary>
	/// マテリアル（シェーダーや値を変えたいとき用）
	/// </summary>
	/// <returns>マテリアル（シェーダーや値を変えたいとき用）</returns>
	Material& GetMaterial();

private:
	std::string texturePath_;
	int textureHandle_ = -1;
	int textureWidth_ = 0;
	int textureHeight_ = 0;
	Color color_ = Color(1.0f, 1.0f, 1.0f, 1.0f);
	float pixelsPerUnit_ = DEFAULT_PIXELS_PER_UNIT;
	Vector2 pivot_ = Vector2(0.5f, 0.5f);
	bool isBillboard_ = false;
	bool isFlipX_ = false;
	Material material_;
};
