#include "Game/UI/GameFont.h"

#include "Engine/Core/Resources.h"
#include "Engine/Debug/Debug.h"

std::string GameFont::displayFontName_ = GameFont::FALLBACK_FONT_NAME;

void GameFont::Setup()
{
	// 入っていなくても困らないよう、代わりのフォントは先に読み込んでおく
	Resources::AddFontFile(FALLBACK_FONT_PATH);
	if (Resources::IsFontAvailable(DISPLAY_FONT_NAME))
	{
		displayFontName_ = DISPLAY_FONT_NAME;
	}
	else
	{
		displayFontName_ = FALLBACK_FONT_NAME;
		Debug::LogWarning(std::string(DISPLAY_FONT_NAME) + " が無いので " + FALLBACK_FONT_NAME + " を使います");
	}
}

const std::string& GameFont::GetDisplayFontName()
{
	return displayFontName_;
}
