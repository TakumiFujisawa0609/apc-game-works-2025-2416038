#include "Engine/UI/UIDraw.h"

#include <cmath>
#include <vector>
#include <DxLib.h>
#include "Engine/Core/TextEncoding.h"
#include "Engine/Math/Mathf.h"
#include "Engine/UI/UIElement.h"

namespace
{
	// 行の間のすき間（文字の大きさに対する割合）
	constexpr float LINE_SPACING = 0.25f;

	/// <summary>
	/// 文字列を改行で分ける
	/// </summary>
	/// <param name="text">文字列</param>
	/// <returns>1 行ずつの文字列</returns>
	std::vector<std::wstring> SplitLines(const std::wstring& text)
	{
		std::vector<std::wstring> lines;
		size_t start = 0;
		while (true)
		{
			const size_t end = text.find(L'\n', start);
			if (end == std::wstring::npos)
			{
				lines.push_back(text.substr(start));
				break;
			}
			lines.push_back(text.substr(start, end - start));
			start = end + 1;
		}
		return lines;
	}

	/// <summary>
	/// 基準解像度の大きさを画面のピクセルに直す（0 は 0 のまま、それ以外は 1 以上）
	/// </summary>
	/// <param name="size">基準解像度の大きさ</param>
	/// <param name="scale">拡大率</param>
	/// <returns>画面のピクセル</returns>
	int ScaleSize(int size, float scale)
	{
		if (size <= 0)
		{
			return 0;
		}
		return (std::max)(1, static_cast<int>(std::lround(static_cast<float>(size) * scale)));
	}
}

namespace UIDraw
{
	void DrawTextInRect(const std::string& text, float left, float top, float width, float height, const TextStyle& style)
	{
		if (text.empty() || style.color.a <= 0.0f)
		{
			return;
		}
		const float scale = UIElement::GetScale();
		const int fontSize = ScaleSize(style.fontSize, scale);
		const int outlineSize = ScaleSize(style.outlineSize, scale);
		const int font = Resources::GetFont(fontSize, style.thickness, outlineSize, style.fontName);
		if (font == -1)
		{
			return;
		}

		const std::vector<std::wstring> lines = SplitLines(TextEncoding::Utf8ToWide(text));
		const float lineHeight = static_cast<float>(fontSize) * (1.0f + LINE_SPACING);
		const float blockHeight = lineHeight * static_cast<float>(lines.size()) - static_cast<float>(fontSize) * LINE_SPACING;
		float y = top + (height - blockHeight) * 0.5f;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(Mathf::Clamp01(style.color.a) * 255.0f));
		const unsigned int color = style.color.WithAlpha(1.0f).ToDxColor();
		const unsigned int edgeColor = style.outlineColor.WithAlpha(1.0f).ToDxColor();
		for (const std::wstring& line : lines)
		{
			const float lineWidth = static_cast<float>(GetDrawStringWidthToHandle(line.c_str(), static_cast<int>(line.size()), font));
			float x = left;
			if (style.alignment == TEXT_ALIGNMENT::CENTER)
			{
				x = left + (width - lineWidth) * 0.5f;
			}
			else if (style.alignment == TEXT_ALIGNMENT::RIGHT)
			{
				x = left + width - lineWidth;
			}
			DrawStringToHandle(static_cast<int>(x), static_cast<int>(y), line.c_str(), color, font, edgeColor);
			y += lineHeight;
		}
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	void DrawRect(float left, float top, float width, float height, const Color& color)
	{
		if (color.a <= 0.0f)
		{
			return;
		}
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(Mathf::Clamp01(color.a) * 255.0f));
		DrawBoxAA(left, top, left + width, top + height, color.WithAlpha(1.0f).ToDxColor(), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	bool Contains(float x, float y, float left, float top, float width, float height)
	{
		return x >= left && x < left + width && y >= top && y < top + height;
	}
}
