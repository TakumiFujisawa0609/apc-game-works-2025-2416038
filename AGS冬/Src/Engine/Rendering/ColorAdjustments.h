#pragma once

#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PostEffect.h"

// 色調補正（色相・彩度・明るさ・コントラスト・ガンマ。Unity の Color Adjustments 相当）
// シェーダーは Src/Engine/Shader/PostEffect/ColorAdjustmentsPS.hlsl。
class ColorAdjustments : public PostEffect
{
public:
	ColorAdjustments();

	const char* GetTypeName() const override;
	void Awake() override;
	void OnInspectorGUI() override;
	void Render(int source, int destination) override;

	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 彩度を設定する
	/// </summary>
	/// <param name="saturation">彩度（-1 で白黒、0 でそのまま、+ で鮮やか）</param>
	void SetSaturation(float saturation);

	/// <summary>
	/// 明るさを設定する
	/// </summary>
	/// <param name="brightness">明るさ（-1〜1。0 でそのまま）</param>
	void SetBrightness(float brightness);

	/// <summary>
	/// コントラストを設定する
	/// </summary>
	/// <param name="contrast">コントラスト（-1〜1。0 でそのまま）</param>
	void SetContrast(float contrast);

private:
	// シェーダー
	static constexpr const char* SHADER_NAME = "ColorAdjustments";

	float hueShift_ = 0.0f;
	float saturation_ = 0.15f;
	float brightness_ = 0.0f;
	float contrast_ = 0.05f;
	float gamma_ = 1.0f;
	Material material_;
};
