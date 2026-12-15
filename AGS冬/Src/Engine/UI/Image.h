#pragma once

#include <string>
#include "Engine/Math/Color.h"
#include "Engine/UI/UIElement.h"

// 画面に画像（または単色の四角）を描く（Unity の UI.Image 相当）
// 画像が無ければ色で塗りつぶす（パネルや背景の帯に使う）。
class Image : public UIElement
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="texturePath">画像のパス（空なら単色の四角）</param>
	explicit Image(const std::string& texturePath = "");

	const char* GetTypeName() const override;
	void RenderUI() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 画像を設定する
	/// </summary>
	/// <param name="texturePath">画像のパス（Game/ からの相対パス。空なら単色の四角）</param>
	/// <returns>読み込めたら true</returns>
	bool SetTexture(const std::string& texturePath);

	/// <summary>
	/// 大きさを画像のピクセル数に合わせる（Unity の Set Native Size）
	/// </summary>
	void SetNativeSize();

	/// <summary>
	/// 色を設定する（画像に掛ける。画像が無ければ塗りつぶしの色）
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

private:
	std::string texturePath_;
	int textureHandle_ = -1;
	Color color_ = Color::WHITE;
};
