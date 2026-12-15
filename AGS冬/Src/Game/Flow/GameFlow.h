#pragma once

#include "Engine/Scene/Component.h"

class DamageEffect;
class GameHud;
class GimmickSpawner;
class PanelGrid;
class PauseMenu;
class PlayerAnimation;
class PlayerHealth;
class UIMenu;

// ゲームの流れ
enum class GAME_STATE
{
	READY,		// 始まる前のカウントダウン（動けない）
	PLAYING,	// 遊んでいる（残り時間が減る）
	CLEAR,		// 時間いっぱい生き残った
	GAME_OVER,	// ハートがなくなった
};

// GameFlow が使う相手（シーンが作って渡す）
struct GameFlowContext
{
	PlayerHealth* health = nullptr;
	PlayerAnimation* animation = nullptr;
	PanelGrid* grid = nullptr;
	GameHud* hud = nullptr;
	DamageEffect* damageEffect = nullptr;
	PauseMenu* pauseMenu = nullptr;
	UIMenu* resultMenu = nullptr;
	GimmickSpawner* gimmicks = nullptr;
};

// ゲームの進行役（カウントダウン → 4 分間 → クリア / ゲームオーバー → 結果のメニュー）
// Unity でよく作る GameManager の役。Game シーンに 1 つ置く。
// ギミックを出す役（GameDirector）は別にあり、ここからは「今何秒目か」「遊んでいる最中か」だけを見せる。
class GameFlow : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">使う相手</param>
	explicit GameFlow(const GameFlowContext& context);

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void Update() override;
	void OnDestroy() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 今の状態
	/// </summary>
	/// <returns>状態</returns>
	GAME_STATE GetState() const;

	/// <summary>
	/// 遊んでいる最中か（ギミックを動かしてよいか）
	/// </summary>
	/// <returns>遊んでいる最中なら true</returns>
	bool IsPlaying() const;

	/// <summary>
	/// 遊び始めてからの時間（秒）
	/// </summary>
	/// <returns>経過時間</returns>
	float GetElapsedTime() const;

	/// <summary>
	/// 残り時間（秒）
	/// </summary>
	/// <returns>残り時間</returns>
	float GetRemainingTime() const;

	/// <summary>
	/// 経過時間を変える（デバッグで、進行表の好きな時間から試すため）
	/// </summary>
	/// <param name="time">経過時間（秒）</param>
	void SetElapsedTime(float time);

private:
	// 残り時間が少ないとみなす時間（秒）
	static constexpr float DANGER_TIME = 30.0f;

	// 危険の色合いに変わるのにかける時間（秒）
	static constexpr float DANGER_FADE_TIME = 2.0f;

	// クリアしてから結果のメニューを出すまでの時間（秒）
	static constexpr float RESULT_DELAY = 2.5f;

	// ゲームオーバーで、やられた動きの終わりを待つ最大の時間（秒。動きが無い・止まったときの保険。やられた動きは約 4.6 秒）
	static constexpr float DEATH_WAIT_MAX_TIME = 6.0f;

	// ゲームオーバーで、暗くし始めてからメニューを出すまでの時間（秒。HUD が暗くしきる 0.6 秒より少し後）
	static constexpr float RESULT_MENU_DELAY_AFTER_DIM = 0.8f;

	/// <summary>
	/// 状態を変える
	/// </summary>
	/// <param name="state">新しい状態</param>
	void ChangeState(GAME_STATE state);

	/// <summary>
	/// カウントダウンを進める
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void UpdateReady(float deltaTime);

	/// <summary>
	/// 遊んでいる間を進める
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void UpdatePlaying(float deltaTime);

	/// <summary>
	/// 終わった後を進める（少し待って結果のメニューを出す）
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void UpdateFinished(float deltaTime);

	/// <summary>
	/// ダメージを受けたとき（PlayerHealth から呼ばれる）
	/// </summary>
	/// <param name="hp">残りの体力</param>
	void OnDamaged(int hp);

	GameFlowContext context_;

	// 調整用パラメータ
	float timeLimit_ = 240.0f;		// 制限時間（秒）
	float countdownTime_ = 3.0f;	// カウントダウンの時間（秒）

	GAME_STATE state_ = GAME_STATE::READY;
	float stateTimer_ = 0.0f;
	float elapsedTime_ = 0.0f;
	int lastCountdown_ = -1;
	bool hasAnnouncedDanger_ = false;
	bool isResultShown_ = false;
	bool isDimStarted_ = false;	// ゲームオーバーで、画面を暗くし始めたか
	float dimTimer_ = 0.0f;		// 暗くし始めてからの時間（秒）
};
