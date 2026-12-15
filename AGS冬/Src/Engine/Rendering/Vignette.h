#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/PostEffect.h"

// ビネット（画面の四隅を暗くする。Unity の Vignette 相当）
// 中心からの距離で色を混ぜる。シェーダーは Src/Engine/Shader/PostEffect/VignettePS.hlsl。
class Vignette : public PostEffect
{
public:
	Vignette();

	const char* GetTypeName() const override;
	void Awake() override;
	void OnInspectorGUI() override;
	void Render(int source, int destination) override;

	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 強さを設定する
	/// </summary>
	/// <param name="intensity">強さ（0〜1）</param>
	void SetIntensity(float intensity);

	/// <summary>
	/// 強さ
	/// </summary>
	/// <returns>強さ（0〜1）</returns>
	float GetIntensity() const;

	/// <summary>
	/// 混ぜる色を設定する
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 混ぜる色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

private:
	// シェーダー
	static constexpr const char* SHADER_NAME = "Vignette";

	// 暗くなり始める位置（中心から角までを約 1.4 としたとき）
	static constexpr float INNER_RADIUS = 0.45f;

	float intensity_ = 0.35f;
	float smoothness_ = 0.9f;
	Color color_ = Color(0.0f, 0.0f, 0.0f, 1.0f);
	Material material_;
};
