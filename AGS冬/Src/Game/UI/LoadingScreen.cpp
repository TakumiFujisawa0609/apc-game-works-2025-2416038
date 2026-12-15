#include "Game/UI/LoadingScreen.h"

#include <string>
#include "Engine/Core/Screen.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/UI/UIDraw.h"
#include "Engine/UI/UIElement.h"
#include "Game/UI/GameFont.h"

namespace
{
	// 文字と線の色（メニューの選択中と同じ黄色で、進んだ分を見せる）
	const Color TEXT_COLOR = Color::WHITE;
	const Color BAR_BACK_COLOR = Color(1.0f, 1.0f, 1.0f, 0.2f);
	const Color BAR_COLOR = Color(1.0f, 1.0f, 0.0f);

	// 点の数（「NOW LOADING」の後ろに 0〜3 個を順に出す）
	constexpr int MAX_DOTS = 3;
}

void LoadingScreen::Register()
{
	SceneManager::SetLoadingScreen(&LoadingScreen::Draw);
}

void LoadingScreen::Draw(float progress, float elapsed)
{
	const float scale = UIElement::GetScale();
	const float screenWidth = static_cast<float>(Screen::GetWidth());
	const float screenHeight = static_cast<float>(Screen::GetHeight());
	const float alpha = Mathf::Clamp01(elapsed / FADE_IN_TIME);

	// 文字（点の数で文字の幅が変わって揺れないよう、右揃えではなく左揃えで置く）
	const float textWidth = TEXT_WIDTH * scale;
	const float textHeight = static_cast<float>(FONT_SIZE) * scale;
	const float left = screenWidth - MARGIN_RIGHT * scale - textWidth;
	const float top = screenHeight - MARGIN_BOTTOM * scale - textHeight - (BAR_GAP + BAR_HEIGHT) * scale;
	const int dots = static_cast<int>(elapsed / DOT_INTERVAL) % (MAX_DOTS + 1);

	TextStyle style;
	style.fontSize = FONT_SIZE;
	style.thickness = GameFont::DISPLAY_FONT_THICKNESS;
	style.color = TEXT_COLOR.WithAlpha(alpha);
	style.alignment = TEXT_ALIGNMENT::LEFT;
	style.fontName = GameFont::GetDisplayFontName();
	UIDraw::DrawTextInRect("NOW LOADING" + std::string(static_cast<size_t>(dots), '.'), left, top, textWidth, textHeight, style);

	// 進み具合の線
	const float barTop = top + textHeight + BAR_GAP * scale;
	const float barHeight = BAR_HEIGHT * scale;
	UIDraw::DrawRect(left, barTop, textWidth, barHeight, BAR_BACK_COLOR.WithAlpha(BAR_BACK_COLOR.a * alpha));
	UIDraw::DrawRect(left, barTop, textWidth * Mathf::Clamp01(progress), barHeight, BAR_COLOR.WithAlpha(alpha));
}
