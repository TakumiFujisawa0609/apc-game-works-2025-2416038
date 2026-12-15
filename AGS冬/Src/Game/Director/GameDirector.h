#pragma once

#include <random>
#include <vector>
#include "Engine/Scene/Component.h"
#include "Game/Director/TimelineEvent.h"

class GameFlow;
class GameHud;
class GimmickSpawner;
class PlayerHealth;
class StudioLights;
class TvScreen;

// GameDirector が使う相手（シーンが作って渡す）
struct GameDirectorContext
{
	GameFlow* flow = nullptr;
	GimmickSpawner* gimmicks = nullptr;
	StudioLights* lights = nullptr;
	TvScreen* tv = nullptr;
	GameHud* hud = nullptr;
	PlayerHealth* health = nullptr;
};

// 番組の進行表（タイムライン）に沿って、ギミックと演出を出す役
// 「何秒に何を出すか」を Resource/Data/Timeline.json に書いておき、GameFlow の経過時間がその時間になったら出す。
// 難しさの調整を、コードを直さずに JSON（と ImGui の編集画面）だけでできるようにするのが目的。
// テレビには、次に来るギミックの予告カードを映す（番組の「次はこれ！」の見せ方）。
class GameDirector : public Component
{
public:
	// 進行表のファイル
	static constexpr const char* TIMELINE_PATH = "Resource/Data/Timeline.json";

	/// <summary>
	/// 予告カードの画像のパス
	/// </summary>
	/// <param name="type">イベントの種類</param>
	/// <param name="card">カード（TV_CARD のとき）</param>
	/// <returns>パス（カードが無ければ nullptr）</returns>
	static const char* GetCardPath(TIMELINE_EVENT_TYPE type, TV_CARD card);

	/// <summary>
	/// 予告カードの画像を、先に読み込んでおく
	/// </summary>
	static void Preload();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">使う相手</param>
	explicit GameDirector(const GameDirectorContext& context);

	const char* GetTypeName() const override;
	void Awake() override;
	void Update() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 進行表を読み込む
	/// </summary>
	/// <returns>読めたら true</returns>
	bool LoadTimeline();

	/// <summary>
	/// 進行表を保存する
	/// </summary>
	/// <returns>保存できたら true</returns>
	bool SaveTimeline() const;

	/// <summary>
	/// イベントを 1 つ、すぐに出す
	/// </summary>
	/// <param name="timelineEvent">イベント</param>
	void Fire(const TimelineEvent& timelineEvent);

private:
	// カードをテレビに映しておく時間（秒）
	static constexpr float CARD_TIME = 2.2f;

	// 経過時間がこれより大きく飛んだら、時間を飛ばしたとみなす（秒。ふつうの 1 フレームより十分大きい）
	static constexpr float JUMP_THRESHOLD = 1.0f;

	/// <summary>
	/// 経過時間が飛んだとき（ImGui で進めたなど）、出ているものを片付けて、その時間から出し直す
	/// </summary>
	/// <param name="time">新しい経過時間（秒）</param>
	void Seek(float time);

	/// <summary>
	/// ゲームが終わったとき（クリア・ゲームオーバー）の片付け
	/// </summary>
	void OnFinished();

	/// <summary>
	/// テレビにカードを映す（クイズの間は映さない）
	/// </summary>
	/// <param name="path">画像のパス</param>
	/// <param name="duration">映しておく時間（秒）</param>
	void ShowCard(const char* path, float duration);

	/// <summary>
	/// CM を進める（テレビの残り時間のバー）
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void UpdateCommercial(float deltaTime);

	/// <summary>
	/// 進行表を時間の順に並べる
	/// </summary>
	void SortEvents();

	/// <summary>
	/// 「ばらばら（-1）」なら選び、そうでなければそのまま返す
	/// </summary>
	/// <param name="value">値</param>
	/// <param name="count">選べる数</param>
	/// <returns>0 〜 count-1</returns>
	int PickIfRandom(int value, int count);

	/// <summary>
	/// 選んでいるイベントの編集画面（ImGui）
	/// </summary>
	/// <param name="timelineEvent">イベント</param>
	void DrawEventEditor(TimelineEvent& timelineEvent);

	GameDirectorContext context_;
	std::vector<TimelineEvent> events_;
	std::mt19937 random_;
	size_t nextIndex_ = 0;			// 次に出すイベントの番号
	float lastTime_ = 0.0f;			// 前のフレームの経過時間
	bool wasPlaying_ = false;
	float cardTimer_ = 0.0f;		// カードを映している残り時間（0 以下で何も映していない）
	float commercialTimer_ = 0.0f;	// CM の残り時間
	float commercialTime_ = 0.0f;	// CM の長さ

	// ImGui 用
	int selectedIndex_ = -1;
	float seekTime_ = 0.0f;
	float timeScale_ = 1.0f;
	bool isGodMode_ = false;
	bool isEnabled_ = true;	// 進行表に沿って出すか（切ると、手で出して試せる）
};
