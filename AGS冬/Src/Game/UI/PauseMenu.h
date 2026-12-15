#pragma once

#include "Engine/Core/Cursor.h"
#include "Engine/Scene/Component.h"

class UIMenu;
class Scene;
class SettingsMenu;
class Transform;

// ゲーム中のポーズ（Esc / Start で開く）
// ポーズ中は「時間を止める（timeScale = 0）」「ゲームの操作を止める」「カーソルを出す」の 3 つを行い、閉じたら元に戻す。
// 物理・アニメーション・タイマーは deltaTime で動いているので、timeScale を 0 にするだけで全部止まる
// （個々のコンポーネントがポーズを知らなくてよい）。メニューと BGM は時間の影響を受けないので動き続ける。
class PauseMenu : public Component
{
public:
	// パネルの大きさ（基準解像度の単位）
	static constexpr float PANEL_WIDTH = 520.0f;
	static constexpr float PANEL_HEIGHT = 340.0f;

	// 描く順番（HUD より上、設定画面より下）
	static constexpr int SORTING_ORDER = 100;

	/// <summary>
	/// ポーズメニューを作る（設定画面も一緒に作る）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">親（nullptr なら親なし）</param>
	/// <returns>ポーズメニュー</returns>
	static PauseMenu* Create(Scene& scene, Transform* parent);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="menu">表示に使うメニュー</param>
	/// <param name="settingsMenu">設定画面</param>
	PauseMenu(UIMenu* menu, SettingsMenu* settingsMenu);

	const char* GetTypeName() const override;
	void Update() override;
	void OnDestroy() override;

	/// <summary>
	/// ポーズする
	/// </summary>
	void Pause();

	/// <summary>
	/// ゲームに戻る
	/// </summary>
	void Resume();

	/// <summary>
	/// ポーズ中か
	/// </summary>
	/// <returns>ポーズ中なら true</returns>
	bool IsPaused() const;

private:
	// タイトルへ戻るときのフェードの時間（秒）
	static constexpr float FADE_DURATION = 0.5f;

	/// <summary>
	/// 設定画面を開く
	/// </summary>
	void OpenSettings();

	/// <summary>
	/// タイトルへ戻る
	/// </summary>
	void ReturnToTitle();

	/// <summary>
	/// 止めていたものを元に戻す（Resume とシーンを抜けるときに使う）
	/// </summary>
	void RestoreGameState();

	UIMenu* menu_ = nullptr;
	SettingsMenu* settingsMenu_ = nullptr;
	bool isPaused_ = false;
	float previousTimeScale_ = 1.0f;
	CURSOR_LOCK_MODE previousLockState_ = CURSOR_LOCK_MODE::NONE;
};
