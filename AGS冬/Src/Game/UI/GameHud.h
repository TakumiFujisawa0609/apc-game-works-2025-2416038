#pragma once

#include <string>
#include <vector>
#include "Engine/Math/Color.h"
#include "Engine/Scene/Component.h"

class Image;
class Scene;
class Text;

// ゲーム中の表示（左上のタイマーとハート・真ん中のメッセージ・結果の文字）
// 見た目は旧版のまま：左上の灰色の枠（TimeBox.png）に時計のアイコンと残り時間、その下にハートが並ぶ。
// 結果は上の真ん中に「GAME CLEAR」「GAME OVER」と出し、ゲームオーバーは画面を暗くする。
// 表示するだけで、値は GameFlow が入れる（UI がゲームの状態を探しに行かない。Unity の MVP の View の役）。
//
// 位置は旧版の 1920×1080 の値を、基準解像度（高さ 720）に直して使う（÷1.5）。
class GameHud : public Component
{
public:
	// 画像（旧版と同じ）
	static constexpr const char* HEART_TEXTURE_PATH = "Resource/Texture/Heart.png";
	static constexpr const char* HEART_LOST_TEXTURE_PATH = "Resource/Texture/HeartLost.png";
	static constexpr const char* TIME_BOX_TEXTURE_PATH = "Resource/Texture/TimeBox.png";
	static constexpr const char* CLOCK_TEXTURE_PATH = "Resource/Texture/Clock.png";

	/// <summary>
	/// HUD を作る
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="maxHp">ハートの数</param>
	/// <returns>HUD</returns>
	static GameHud* Create(Scene& scene, int maxHp);

	/// <summary>
	/// 画像を先読みする（シーンの OnPreload で呼ぶ）
	/// </summary>
	static void Preload();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="hearts">ハートの画像（左から）</param>
	/// <param name="timerText">残り時間の文字</param>
	/// <param name="messageText">真ん中のメッセージの文字</param>
	/// <param name="subMessageText">メッセージの下の小さい文字</param>
	/// <param name="resultText">結果の文字（上の真ん中）</param>
	/// <param name="resultOverlay">ゲームオーバーで画面を暗くする四角</param>
	GameHud(const std::vector<Image*>& hearts, Text* timerText, Text* messageText, Text* subMessageText, Text* resultText, Image* resultOverlay);

	const char* GetTypeName() const override;
	void Update() override;

	/// <summary>
	/// ハートの数を表示する（減ったハートはしばらく点滅させる）
	/// </summary>
	/// <param name="hp">残りの体力</param>
	void SetHp(int hp);

	/// <summary>
	/// 残り時間を表示する
	/// </summary>
	/// <param name="seconds">残り時間（秒）</param>
	/// <param name="isDanger">残りが少ないか（赤くする）</param>
	void SetRemainingTime(float seconds, bool isDanger);

	/// <summary>
	/// 真ん中にメッセージを出す（上から落ちてくるように出る）
	/// </summary>
	/// <param name="message">メッセージ</param>
	/// <param name="color">色</param>
	/// <param name="duration">出しておく時間（秒。0 以下なら消すまで出しておく）</param>
	/// <param name="subMessage">下の小さい文字</param>
	void ShowMessage(const std::string& message, const Color& color, float duration, const std::string& subMessage = "");

	/// <summary>
	/// メッセージを消す
	/// </summary>
	void HideMessage();

	/// <summary>
	/// 結果を出す（旧版と同じく上の真ん中に大きく。ゲームオーバーなら画面を暗くする）
	/// </summary>
	/// <param name="isClear">クリアなら true、ゲームオーバーなら false</param>
	void ShowResult(bool isClear);

private:
	// ハート：中心が (66.7 + 73.3i, 126.7)、大きさ 42.7（旧版：中心 (100 + 110i, 190)、64px）
	static constexpr float HEART_SIZE = 42.7f;
	static constexpr float HEART_SPACING = 73.3f;
	static constexpr float HEART_CENTER_X = 66.7f;
	static constexpr float HEART_CENTER_Y = 126.7f;

	// 時計のアイコン：中心 (80, 60)、大きさ 64×48（旧版：中心 (120, 90)、1600×1200 の画像を 0.06 倍）
	static constexpr float CLOCK_CENTER_X = 80.0f;
	static constexpr float CLOCK_CENTER_Y = 60.0f;
	static constexpr float CLOCK_WIDTH = 64.0f;
	static constexpr float CLOCK_HEIGHT = 48.0f;

	// 残り時間の文字：左上 (116.7, 32)、大きさ 53（旧版：(175, 48)、80）
	static constexpr float TIMER_LEFT = 116.7f;
	static constexpr float TIMER_TOP = 32.0f;
	static constexpr int TIMER_FONT_SIZE = 53;

	// 結果の文字：上から 30.7（旧版：y 46、80）
	static constexpr float RESULT_TOP = 30.7f;
	static constexpr int RESULT_FONT_SIZE = 53;

	// 基準解像度の大きさ（TimeBox.png は画面全体の大きさの画像なので、この大きさで左上に置く）
	static constexpr float REFERENCE_WIDTH = 1280.0f;
	static constexpr float REFERENCE_HEIGHT = 720.0f;

	// ゲームオーバーで画面を暗くする濃さ（旧版の 150 / 255）
	static constexpr float GAME_OVER_OVERLAY_ALPHA = 150.0f / 255.0f;

	// ゲームオーバーで画面を暗くするのにかける時間（秒）
	static constexpr float RESULT_FADE_TIME = 0.6f;

	// 結果の暗い四角の描く順番（3D の上・結果のメニューの下）
	static constexpr int RESULT_OVERLAY_SORTING_ORDER = 50;

	// メッセージの文字の大きさ
	static constexpr int MESSAGE_FONT_SIZE = 96;

	// メッセージの位置（基準解像度の単位。画面の中心から上へ）
	static constexpr float MESSAGE_Y = 80.0f;

	// メッセージが出るときに上から落ちてくる距離と時間（秒）
	// 文字の大きさを毎フレーム変えると、大きさごとにフォントが作られて重くなるので、位置で動きを付ける
	static constexpr float MESSAGE_DROP_DISTANCE = 40.0f;
	static constexpr float MESSAGE_DROP_TIME = 0.18f;

	// メッセージが消えるのにかける時間（秒）
	static constexpr float MESSAGE_FADE_TIME = 0.3f;

	// 減ったハートを点滅させる時間（秒）
	static constexpr float HEART_LOST_BLINK_TIME = 1.0f;

	std::vector<Image*> hearts_;
	Text* timerText_ = nullptr;
	Text* messageText_ = nullptr;
	Text* subMessageText_ = nullptr;
	Text* resultText_ = nullptr;
	Image* resultOverlay_ = nullptr;
	Color resultTextColor_ = Color::WHITE;	// 結果の文字の元の色（だんだん濃くするので覚えておく）
	float resultFadeTimer_ = -1.0f;			// 暗くし始めてからの時間（秒。暗くしていなければ -1）

	int hp_ = 0;
	float heartBlinkTimer_ = 0.0f;
	Color messageColor_ = Color::WHITE;
	float messageTimer_ = 0.0f;
	float messageDuration_ = 0.0f;
	float messageAge_ = 0.0f;
};
