#include "Game/UI/GameHud.h"

#include <cmath>
#include <cstdio>
#include "Engine/Core/Resources.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Vector2.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Engine/UI/Image.h"
#include "Engine/UI/Text.h"
#include "Engine/UI/UIDraw.h"
#include "Game/UI/GameFont.h"

namespace
{
	// 文字の縁取り
	const Color OUTLINE_COLOR = Color(0.04f, 0.05f, 0.12f);
	constexpr int OUTLINE_SIZE = 3;

	// 残り時間の文字の色（ふつう・残りが少ないとき）
	const Color TIMER_COLOR = Color::WHITE;
	const Color TIMER_DANGER_COLOR = Color(1.0f, 0.3f, 0.25f);

	/// <summary>
	/// 文字を作る
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親</param>
	/// <param name="name">名前</param>
	/// <param name="fontSize">文字の大きさ</param>
	/// <param name="anchor">画面のどこを基準にするか（0〜1。y は上が 1）</param>
	/// <param name="position">基準からの位置</param>
	/// <param name="size">大きさ</param>
	/// <returns>文字</returns>
	Text* CreateText(Scene& scene, Transform* parent, const std::string& name, int fontSize, const Vector2& anchor, const Vector2& position, const Vector2& size)
	{
		GameObject* gameObject = scene.CreateGameObject(name);
		gameObject->GetTransform()->SetParent(parent, false);
		Text* text = gameObject->AddComponent<Text>("", fontSize);
		text->SetAnchor(anchor);
		text->SetAnchoredPosition(position);
		text->SetSize(size);
		text->SetOutline(OUTLINE_COLOR, OUTLINE_SIZE);
		return text;
	}
	/// <summary>
	/// 画像を作る（画面の左上を基準に、左上の位置で置く）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親</param>
	/// <param name="name">名前</param>
	/// <param name="texturePath">画像のパス</param>
	/// <param name="topLeft">画面の左上からの位置（基準解像度の単位。y は下向き）</param>
	/// <param name="size">大きさ</param>
	/// <returns>画像</returns>
	Image* CreateImage(Scene& scene, Transform* parent, const std::string& name, const char* texturePath, const Vector2& topLeft, const Vector2& size)
	{
		GameObject* gameObject = scene.CreateGameObject(name);
		gameObject->GetTransform()->SetParent(parent, false);
		Image* image = gameObject->AddComponent<Image>(texturePath);
		image->SetAnchor(Vector2(0.0f, 1.0f));
		image->SetPivot(Vector2(0.0f, 1.0f));
		image->SetAnchoredPosition(Vector2(topLeft.x, -topLeft.y));
		image->SetSize(size);
		return image;
	}
}
GameHud* GameHud::Create(Scene& scene, int maxHp)
{
	GameObject* root = scene.CreateGameObject("HUD");
	Transform* parent = root->GetTransform();
	const std::string& displayFont = GameFont::GetDisplayFontName();

	// 左上の灰色の枠（画面全体の大きさの画像なので、左上に合わせて基準解像度の大きさで置く）
	CreateImage(scene, parent, "Time Box", TIME_BOX_TEXTURE_PATH, Vector2(0.0f, 0.0f), Vector2(REFERENCE_WIDTH, REFERENCE_HEIGHT));

	// 時計のアイコン
	CreateImage(scene, parent, "Clock", CLOCK_TEXTURE_PATH,
		Vector2(CLOCK_CENTER_X - CLOCK_WIDTH * 0.5f, CLOCK_CENTER_Y - CLOCK_HEIGHT * 0.5f), Vector2(CLOCK_WIDTH, CLOCK_HEIGHT));

	// 残り時間（旧版と同じく白。枠の上なので縁取りは無し）
	Text* timerText = CreateText(scene, parent, "Timer", TIMER_FONT_SIZE, Vector2(0.0f, 1.0f), Vector2(TIMER_LEFT, -TIMER_TOP), Vector2(260.0f, static_cast<float>(TIMER_FONT_SIZE)));
	timerText->SetPivot(Vector2(0.0f, 1.0f));
	timerText->SetAlignment(TEXT_ALIGNMENT::LEFT);
	timerText->SetFontName(displayFont);
	timerText->SetFontThickness(GameFont::DISPLAY_FONT_THICKNESS);
	timerText->SetOutline(OUTLINE_COLOR, 0);
	timerText->SetColor(TIMER_COLOR);

	// ハート（タイマーの下）
	std::vector<Image*> hearts;
	for (int i = 0; i < maxHp; ++i)
	{
		const float centerX = HEART_CENTER_X + HEART_SPACING * static_cast<float>(i);
		hearts.push_back(CreateImage(scene, parent, "Heart " + std::to_string(i), HEART_TEXTURE_PATH,
			Vector2(centerX - HEART_SIZE * 0.5f, HEART_CENTER_Y - HEART_SIZE * 0.5f), Vector2(HEART_SIZE, HEART_SIZE)));
	}

	// ゲームオーバーで画面を暗くする四角（画像なしの Image は色の四角になる。画面より大きくして全体を覆う）
	GameObject* overlayObject = scene.CreateGameObject("Result Overlay");
	overlayObject->GetTransform()->SetParent(parent, false);
	Image* resultOverlay = overlayObject->AddComponent<Image>();
	resultOverlay->SetAnchor(Vector2(0.5f, 0.5f));
	resultOverlay->SetSize(Vector2(REFERENCE_WIDTH * 4.0f, REFERENCE_HEIGHT * 2.0f));
	resultOverlay->SetColor(Color::BLACK.WithAlpha(GAME_OVER_OVERLAY_ALPHA));
	resultOverlay->SetSortingOrder(RESULT_OVERLAY_SORTING_ORDER);
	resultOverlay->SetEnabled(false);

	// 結果の文字（上の真ん中）
	Text* resultText = CreateText(scene, parent, "Result", RESULT_FONT_SIZE, Vector2(0.5f, 1.0f), Vector2(0.0f, -RESULT_TOP), Vector2(900.0f, static_cast<float>(RESULT_FONT_SIZE)));
	resultText->SetPivot(Vector2(0.5f, 1.0f));
	resultText->SetFontName(displayFont);
	resultText->SetFontThickness(GameFont::DISPLAY_FONT_THICKNESS);
	resultText->SetOutline(OUTLINE_COLOR, 0);
	resultText->SetSortingOrder(RESULT_OVERLAY_SORTING_ORDER + 1);
	resultText->SetEnabled(false);

	// メッセージ（カウントダウンなど。画面の真ん中より少し上。英字は旧版のフォント）
	Text* messageText = CreateText(scene, parent, "Message", MESSAGE_FONT_SIZE, Vector2(0.5f, 0.5f), Vector2(0.0f, MESSAGE_Y), Vector2(1200.0f, 140.0f));
	messageText->SetFontName(displayFont);
	messageText->SetFontThickness(GameFont::DISPLAY_FONT_THICKNESS);
	Text* subMessageText = CreateText(scene, parent, "Sub Message", 36, Vector2(0.5f, 0.5f), Vector2(0.0f, MESSAGE_Y - 90.0f), Vector2(1200.0f, 60.0f));

	return root->AddComponent<GameHud>(hearts, timerText, messageText, subMessageText, resultText, resultOverlay);
}

void GameHud::Preload()
{
	Resources::PreloadTexture(HEART_TEXTURE_PATH);
	Resources::PreloadTexture(HEART_LOST_TEXTURE_PATH);
	Resources::PreloadTexture(TIME_BOX_TEXTURE_PATH);
	Resources::PreloadTexture(CLOCK_TEXTURE_PATH);
}

GameHud::GameHud(const std::vector<Image*>& hearts, Text* timerText, Text* messageText, Text* subMessageText, Text* resultText, Image* resultOverlay)
	: hearts_(hearts)
	, timerText_(timerText)
	, messageText_(messageText)
	, subMessageText_(subMessageText)
	, resultText_(resultText)
	, resultOverlay_(resultOverlay)
{
	hp_ = static_cast<int>(hearts_.size());
	messageText_->SetColor(Color::WHITE.WithAlpha(0.0f));
	subMessageText_->SetColor(Color::WHITE.WithAlpha(0.0f));
}

const char* GameHud::GetTypeName() const
{
	return "GameHud";
}

void GameHud::Update()
{
	// 時間を止めていても（ヒットストップ・ポーズ）表示は動かす
	const float deltaTime = Time::GetUnscaledDeltaTime();

	// ハート：減った直後は、なくなったハートを点滅させる（どれが減ったかを目で追えるように）
	heartBlinkTimer_ = Mathf::Max(0.0f, heartBlinkTimer_ - deltaTime);
	for (int i = 0; i < static_cast<int>(hearts_.size()); ++i)
	{
		const bool isAlive = i < hp_;
		const bool isJustLost = i == hp_ && heartBlinkTimer_ > 0.0f;
		const bool isBlinkOn = isJustLost && std::fmod(heartBlinkTimer_ * 8.0f, 1.0f) < 0.5f;
		hearts_[i]->SetTexture(isAlive || isBlinkOn ? HEART_TEXTURE_PATH : HEART_LOST_TEXTURE_PATH);
	}

	// メッセージ：上から落ちてきて、時間が来たら薄くなって消える
	messageAge_ += deltaTime;
	float alpha = 1.0f;
	if (messageDuration_ > 0.0f)
	{
		messageTimer_ = Mathf::Max(0.0f, messageTimer_ - deltaTime);
		alpha = Mathf::Clamp01(messageTimer_ / MESSAGE_FADE_TIME);
	}
	else if (messageTimer_ <= 0.0f)
	{
		alpha = 0.0f;
	}
	const float drop = 1.0f - Mathf::Clamp01(messageAge_ / MESSAGE_DROP_TIME);
	messageText_->SetAnchoredPosition(Vector2(0.0f, MESSAGE_Y + MESSAGE_DROP_DISTANCE * drop * drop));
	messageText_->SetColor(messageColor_.WithAlpha(alpha));
	subMessageText_->SetColor(Color::WHITE.WithAlpha(alpha));

	// ゲームオーバー：画面をだんだん暗くして、結果の文字を浮かび上がらせる
	if (resultFadeTimer_ >= 0.0f)
	{
		resultFadeTimer_ += deltaTime;
		const float rate = Mathf::Clamp01(resultFadeTimer_ / RESULT_FADE_TIME);
		resultOverlay_->SetColor(Color::BLACK.WithAlpha(GAME_OVER_OVERLAY_ALPHA * rate));
		resultText_->SetColor(resultTextColor_.WithAlpha(resultTextColor_.a * rate));
	}
}

void GameHud::SetHp(int hp)
{
	if (hp < hp_)
	{
		heartBlinkTimer_ = HEART_LOST_BLINK_TIME;
	}
	hp_ = hp;
}

void GameHud::SetRemainingTime(float seconds, bool isDanger)
{
	// 切り上げて表示する（0:00.3 を「0:00」と出すと、まだ動けるのに終わったように見えるので）
	const int total = static_cast<int>(std::ceil(Mathf::Max(seconds, 0.0f)));
	const int minutes = total / 60;
	const int secondsPart = total % 60;
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%d:%02d", minutes, secondsPart);
	timerText_->SetText(buffer);

	Color color = isDanger ? TIMER_DANGER_COLOR : TIMER_COLOR;
	// 残り 10 秒からは 1 秒ごとに白く光らせる（秒が変わった瞬間が明るい）
	if (isDanger && seconds <= 10.0f && seconds > 0.0f)
	{
		const float pulse = seconds - std::floor(seconds);
		color = Color::Lerp(color, Color::WHITE, pulse * pulse);
	}
	timerText_->SetColor(color);
}

void GameHud::ShowMessage(const std::string& message, const Color& color, float duration, const std::string& subMessage)
{
	messageText_->SetText(message);
	subMessageText_->SetText(subMessage);
	messageColor_ = color;
	messageDuration_ = duration;
	messageTimer_ = duration > 0.0f ? duration : 1.0f;
	messageAge_ = 0.0f;
}

void GameHud::HideMessage()
{
	messageDuration_ = 0.0f;
	messageTimer_ = 0.0f;
}

void GameHud::ShowResult(bool isClear)
{
	HideMessage();
	resultText_->SetText(isClear ? "GAME CLEAR" : "GAME OVER");
	resultText_->SetEnabled(true);
	resultOverlay_->SetEnabled(!isClear);
	if (!isClear)
	{
		// ゲームオーバーは、暗い四角と文字を透明から始めて、だんだん濃くする（Update で進める）
		resultTextColor_ = resultText_->GetColor();
		resultFadeTimer_ = 0.0f;
		resultOverlay_->SetColor(Color::BLACK.WithAlpha(0.0f));
		resultText_->SetColor(resultTextColor_.WithAlpha(0.0f));
	}
}
