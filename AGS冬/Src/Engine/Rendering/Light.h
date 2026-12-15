#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

// 平行光源（Unity の Directional Light 相当）
// Transform の前方向が光の進む向き。最初に有効になったものがメインライトになる。
// 陰影はシェーダー（Common.hlsli の ComputeLighting）で付ける。
class Light : public Component
{
public:
	Light();
	~Light() override;

	const char* GetTypeName() const override;
	void OnEnable() override;
	void OnDisable() override;
	void OnInspectorGUI() override;
	void OnDrawGizmos() override;

	/// <summary>
	/// 光の色（明るさも色の大きさで決まる）
	/// </summary>
	/// <returns>色</returns>
	const Color& GetColor() const;

	/// <summary>
	/// 光の色を変える（暗くするときは黒に近づける）
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 環境光（影になっている面の明るさ）
	/// </summary>
	/// <returns>色</returns>
	const Color& GetAmbientColor() const;

	/// <summary>
	/// 環境光を変える
	/// </summary>
	/// <param name="color">色</param>
	void SetAmbientColor(const Color& color);

	/// <summary>
	/// メインライト（無ければ nullptr）
	/// </summary>
	/// <returns>メインライト（無ければ nullptr）</returns>
	static Light* GetMain();

	/// <summary>
	/// メインライトの光の色（色 × 強さ。メインライトが無いときは既定の明るさの白）
	/// Graphics::SetupFrame がシェーダーの _LightColor に入れる。
	/// </summary>
	/// <returns>メインライトの光の色（色 × 強さ。メインライトが無いときは既定の明るさの白）</returns>
	static Color GetMainLightColor();

	/// <summary>
	/// 環境光（影になっている面の明るさ。Graphics::SetupFrame がシェーダーの _AmbientColor に入れる）
	/// </summary>
	/// <returns>環境光（影になっている面の明るさ。Graphics::SetupFrame がシェーダーの _AmbientColor に入れる）</returns>
	static Color GetMainAmbientColor();

	/// <summary>
	/// 光の進む向き（メインライトが無いときは既定の向き）
	/// </summary>
	/// <returns>光の進む向き（メインライトが無いときは既定の向き）</returns>
	static Vector3 GetMainDirection();

private:
	static Light* main_;

	Color color_ = Color(1.0f, 0.97f, 0.9f);
	float intensity_ = 0.65f;
	Color ambientColor_ = Color(0.42f, 0.45f, 0.52f);
};
