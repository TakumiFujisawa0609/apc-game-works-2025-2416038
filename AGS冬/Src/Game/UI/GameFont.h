#pragma once

#include <string>

// ゲームで使うフォント
// 大きい英字（メニュー・タイマー・GAME CLEAR など）は旧版と同じ「Showcard Gothic」を使う。
// ただし Showcard Gothic は Office に付いてくるフォントで、入っていない PC もある（同梱して配ることもできない）。
// 入っていなければ、同梱の funwari（Resource/Font/funwari.otf）に切り替える。
// 日本語の文字（設定画面など）は Showcard Gothic に無いので、そちらは Engine の既定のフォントのまま。
class GameFont
{
public:
	// 大きい英字に使いたいフォント（旧版と同じ）
	static constexpr const char* DISPLAY_FONT_NAME = "Showcard Gothic";

	// 入っていないときに使う、同梱のフォント
	static constexpr const char* FALLBACK_FONT_PATH = "Resource/Font/funwari.otf";
	static constexpr const char* FALLBACK_FONT_NAME = "funwariround";

	// 旧版の太さ（CreateFontToHandle の 2）
	static constexpr int DISPLAY_FONT_THICKNESS = 2;

	/// <summary>
	/// 使うフォントを決める（Application を初期化した後に 1 回呼ぶ）
	/// </summary>
	static void Setup();

	/// <summary>
	/// 大きい英字に使うフォントの名前
	/// </summary>
	/// <returns>フォントの名前</returns>
	static const std::string& GetDisplayFontName();

private:
	static std::string displayFontName_;
};
