#pragma once

// ロード画面（SceneManager が読み込みの間に描く）
// タイトルやタイマーと同じ英字のフォントで、右下に「NOW LOADING」と点の動き、その下に進み具合の線を出す。
// シーンが無い間に描くので、GameObject ではなく関数で描く（SceneManager::SetLoadingScreen に登録する）。
class LoadingScreen
{
public:
	/// <summary>
	/// SceneManager に登録する（Main.cpp で 1 回呼ぶ）
	/// </summary>
	static void Register();

	/// <summary>
	/// 描く
	/// </summary>
	/// <param name="progress">読み込みの進み具合（0〜1）</param>
	/// <param name="elapsed">ロード画面を出してからの秒数</param>
	static void Draw(float progress, float elapsed);

private:
	// 文字の大きさ・右下からの余白（基準解像度の単位）
	static constexpr int FONT_SIZE = 40;
	static constexpr float MARGIN_RIGHT = 48.0f;
	static constexpr float MARGIN_BOTTOM = 56.0f;
	static constexpr float TEXT_WIDTH = 420.0f;

	// 進み具合の線の太さと、文字との間隔
	static constexpr float BAR_HEIGHT = 4.0f;
	static constexpr float BAR_GAP = 10.0f;

	// 点が 1 つ増える間隔（秒）
	static constexpr float DOT_INTERVAL = 0.35f;

	// 出てくるときに薄い状態から濃くなる時間（秒）
	static constexpr float FADE_IN_TIME = 0.2f;
};
