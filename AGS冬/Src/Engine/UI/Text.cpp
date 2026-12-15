#include "Engine/UI/Text.h"

#include <cstring>
#include <vector>
#include <DxLib.h>
#include "Engine/Core/Resources.h"
#include "Engine/Core/TextEncoding.h"
#include "Engine/Math/Mathf.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

Text::Text(const std::string& text, int fontSize)
	: text_(text)
	, fontSize_(fontSize)
{
	SetSize(Vector2(600.0f, static_cast<float>(fontSize) * 1.5f));
}

const char* Text::GetTypeName() const
{
	return "Text";
}

void Text::RenderUI()
{
	float left = 0.0f;
	float top = 0.0f;
	float width = 0.0f;
	float height = 0.0f;
	GetScreenRect(left, top, width, height);

	TextStyle style;
	style.fontSize = fontSize_;
	style.thickness = fontThickness_;
	style.color = color_;
	style.outlineColor = outlineColor_;
	style.outlineSize = outlineSize_;
	style.alignment = alignment_;
	style.fontName = fontName_;
	UIDraw::DrawTextInRect(text_, left, top, width, height, style);
}

void Text::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	UIElement::OnInspectorGUI();
	strncpy_s(editingText_, text_.c_str(), _TRUNCATE);
	if (ImGui::InputTextMultiline("文字列", editingText_, sizeof(editingText_), ImVec2(0.0f, 60.0f)))
	{
		text_ = editingText_;
	}
	ImGui::SliderInt("大きさ", &fontSize_, 8, 160);
	ImGui::SliderInt("太さ", &fontThickness_, 0, 9);
	ImGui::ColorEdit4("色", &color_.r);
	ImGui::SliderInt("縁の太さ", &outlineSize_, 0, 8);
	if (outlineSize_ > 0)
	{
		ImGui::ColorEdit3("縁の色", &outlineColor_.r);
	}
	const char* alignmentNames[] = { "左", "中央", "右" };
	int alignmentIndex = static_cast<int>(alignment_);
	if (ImGui::Combo("揃え方", &alignmentIndex, alignmentNames, IM_ARRAYSIZE(alignmentNames)))
	{
		alignment_ = static_cast<TEXT_ALIGNMENT>(alignmentIndex);
	}
#endif
}

void Text::SetText(const std::string& text)
{
	text_ = text;
}

const std::string& Text::GetText() const
{
	return text_;
}

void Text::SetFontSize(int fontSize)
{
	fontSize_ = fontSize;
}

void Text::SetColor(const Color& color)
{
	color_ = color;
}

Color Text::GetColor() const
{
	return color_;
}

void Text::SetOutline(const Color& color, int size)
{
	outlineColor_ = color;
	outlineSize_ = size;
}

void Text::SetAlignment(TEXT_ALIGNMENT alignment)
{
	alignment_ = alignment;
}

void Text::SetFontName(const std::string& fontName)
{
	fontName_ = fontName;
}

void Text::SetFontThickness(int thickness)
{
	fontThickness_ = thickness;
}
