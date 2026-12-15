#pragma once

#include <string>
#include "Engine/Core/Resources.h"
#include "Engine/Math/Color.h"

// 文字の横の揃え方
enum class TEXT_ALIGNMENT
{
	LEFT,	// 左揃え
	CENTER,	// 中央揃え
	RIGHT,	// 右揃え
};

// 文字の見た目
struct TextStyle
{
	int fontSize = 32;										// 文字の大きさ（基準解像度の単位）
	int thickness = Resources::DEFAULT_FONT_THICKNESS;		// 太さ（0〜9）
	Color color = Color::WHITE;								// 色
	Color outlineColor = Color::BLACK;						// 縁取りの色
	int outlineSize = 0;									// 縁取りの太さ（基準解像度の単位。0 なら無し）
	TEXT_ALIGNMENT alignment = TEXT_ALIGNMENT::CENTER;		// 横の揃え方
	std::string fontName;									// フォントの名前（空なら既定のフォント）
};

// UI の描画の共通処理（Text・UIMenu など、文字や四角を描く UI から使う）
// 座標は画面のピクセル（UIElement::GetScreenRect で求めたもの）。文字の大きさは基準解像度の単位で受け取り、拡大率を掛けて描く。
namespace UIDraw
{
	/// <summary>
	/// 四角の中に文字を描く（改行で複数行。縦は四角の中央に揃える）
	/// </summary>
	/// <param name="text">文字列（UTF-8）</param>
	/// <param name="left">四角の左</param>
	/// <param name="top">四角の上</param>
	/// <param name="width">四角の幅</param>
	/// <param name="height">四角の高さ</param>
	/// <param name="style">見た目</param>
	void DrawTextInRect(const std::string& text, float left, float top, float width, float height, const TextStyle& style);

	/// <summary>
	/// 塗りつぶした四角を描く（色のアルファで半透明）
	/// </summary>
	/// <param name="left">左</param>
	/// <param name="top">上</param>
	/// <param name="width">幅</param>
	/// <param name="height">高さ</param>
	/// <param name="color">色</param>
	void DrawRect(float left, float top, float width, float height, const Color& color);

	/// <summary>
	/// 点が四角の中にあるか（マウスで選ぶとき用）
	/// </summary>
	/// <param name="x">点の X</param>
	/// <param name="y">点の Y</param>
	/// <param name="left">四角の左</param>
	/// <param name="top">四角の上</param>
	/// <param name="width">四角の幅</param>
	/// <param name="height">四角の高さ</param>
	/// <returns>中にあれば true</returns>
	bool Contains(float x, float y, float left, float top, float width, float height);
}
