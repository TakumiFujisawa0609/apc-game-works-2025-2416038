#pragma once

#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"
#include "Engine/UI/UIDraw.h"
#include "Engine/UI/UIElement.h"

// 画面に文字を描く（Unity の UI.Text / TextMeshProUGUI 相当）
// 文字列は UTF-8。改行（\n）で複数行にできる。縦は四角の中央に揃える。
class Text : public UIElement
{
public:
	// 既定の文字の大きさ（ピクセル）
	static constexpr int DEFAULT_FONT_SIZE = 32;

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="text">文字列（UTF-8）</param>
	/// <param name="fontSize">文字の大きさ（ピクセル）</param>
	explicit Text(const std::string& text = "", int fontSize = DEFAULT_FONT_SIZE);

	const char* GetTypeName() const override;
	void RenderUI() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 文字列を設定する
	/// </summary>
	/// <param name="text">文字列（UTF-8）</param>
	void SetText(const std::string& text);

	/// <summary>
	/// 文字列
	/// </summary>
	/// <returns>文字列</returns>
	const std::string& GetText() const;

	/// <summary>
	/// 文字の大きさを設定する
	/// </summary>
	/// <param name="fontSize">大きさ（ピクセル）</param>
	void SetFontSize(int fontSize);

	/// <summary>
	/// 色を設定する
	/// </summary>
	/// <param name="color">色</param>
	void SetColor(const Color& color);

	/// <summary>
	/// 色
	/// </summary>
	/// <returns>色</returns>
	Color GetColor() const;

	/// <summary>
	/// 縁取りを設定する
	/// </summary>
	/// <param name="color">縁の色</param>
	/// <param name="size">縁の太さ（ピクセル。0 なら縁取りなし）</param>
	void SetOutline(const Color& color, int size);

	/// <summary>
	/// 横の揃え方を設定する
	/// </summary>
	/// <param name="alignment">揃え方</param>
	void SetAlignment(TEXT_ALIGNMENT alignment);

	/// <summary>
	/// フォントを設定する（Resources::AddFontFile で読み込んだもの、または PC に入っているもの）
	/// </summary>
	/// <param name="fontName">フォントの名前（UTF-8。空なら既定のフォント）</param>
	void SetFontName(const std::string& fontName);

	/// <summary>
	/// 太さを設定する
	/// </summary>
	/// <param name="thickness">太さ（0〜9）</param>
	void SetFontThickness(int thickness);

private:

	std::string text_;
	int fontSize_ = DEFAULT_FONT_SIZE;
	int fontThickness_ = Resources::DEFAULT_FONT_THICKNESS;
	Color color_ = Color::WHITE;
	Color outlineColor_ = Color::BLACK;
	int outlineSize_ = 0;
	TEXT_ALIGNMENT alignment_ = TEXT_ALIGNMENT::CENTER;
	std::string fontName_;

#ifdef USE_DEBUG_TOOLS
	// インスペクタで編集中の文字列
	char editingText_[256] = {};
#endif
};
