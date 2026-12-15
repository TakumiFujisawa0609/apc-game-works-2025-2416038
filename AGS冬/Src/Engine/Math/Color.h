#pragma once

// 色（各成分 0〜1。Unity の Color 相当）
struct Color
{
	float r, g, b, a = 1.0f;

	static const Color WHITE;
	static const Color BLACK;
	static const Color GRAY;
	static const Color RED;
	static const Color GREEN;
	static const Color BLUE;
	static const Color YELLOW;
	static const Color CYAN;
	static const Color MAGENTA;
	static const Color ORANGE;

	Color();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="r">赤</param>
	/// <param name="g">緑</param>
	/// <param name="b">青</param>
	/// <param name="a">不透明度</param>
	Color(float r, float g, float b, float a = 1.0f);

	/// <summary>
	/// 0〜255 の値から作る
	/// </summary>
	/// <param name="r">赤</param>
	/// <param name="g">緑</param>
	/// <param name="b">青</param>
	/// <param name="a">不透明度</param>
	/// <returns>色</returns>
	static Color FromBytes(int r, int g, int b, int a = 255);

	/// <summary>
	/// 線形補間
	/// </summary>
	/// <param name="from">開始色</param>
	/// <param name="to">終了色</param>
	/// <param name="t">割合（0〜1）</param>
	/// <returns>補間した色</returns>
	static Color Lerp(const Color& from, const Color& to, float t);

	/// <summary>
	/// DxLib の色（GetColor の戻り値）に変換する
	/// </summary>
	/// <returns>DxLib の色（GetColor の戻り値）</returns>
	unsigned int ToDxColor() const;

	/// <summary>
	/// 不透明度だけ変えた色を返す
	/// </summary>
	/// <param name="alpha">不透明度</param>
	/// <returns>不透明度だけ変えた色</returns>
	Color WithAlpha(float alpha) const;

	/// <summary>
	/// RGB に倍率を掛けた色を返す（不透明度はそのまま）
	/// </summary>
	/// <param name="scale">倍率</param>
	/// <returns>RGB に倍率を掛けた色</returns>
	Color operator*(float scale) const;
};
