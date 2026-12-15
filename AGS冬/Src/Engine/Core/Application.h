#pragma once

#include <string>
#include "Engine/Core/Screen.h"

// 起動時の設定
struct ApplicationSettings
{
	Resolution resolution;				// 解像度
	bool isFullScreen = false;			// フルスクリーンか
	bool isVSync = true;				// 垂直同期を待つか
	int targetFrameRate = 0;			// 1 秒あたりのフレーム数の上限（0 なら上限なし）
	std::wstring title = L"Game";		// ウィンドウのタイトル
};

// アプリケーション本体（DxLib の初期化・メインループ・終了処理）
class Application
{
public:
	// 最大で何回まで 1 フレームに FixedUpdate を呼ぶか（重いときに止まらないように）
	static constexpr int MAX_FIXED_STEPS_PER_FRAME = 5;

	Application();
	~Application();

	/// <summary>
	/// 初期化する
	/// </summary>
	/// <param name="settings">起動時の設定</param>
	/// <returns>成功したか</returns>
	bool Initialize(const ApplicationSettings& settings);

	/// <summary>
	/// メインループを回す（ウィンドウが閉じられるまで戻らない）
	/// </summary>
	void Run();

	/// <summary>
	/// 後片付け
	/// </summary>
	void Finalize();

	/// <summary>
	/// アプリケーションを終わらせる（Unity の Application.Quit 相当。今のフレームが終わったらループを抜ける）
	/// </summary>
	static void Quit();

private:
	/// <summary>
	/// 1 フレーム分の処理
	/// </summary>
	void Tick();

	/// <summary>
	/// ゲームを 1 フレーム進める（FixedUpdate → Update → LateUpdate）
	/// </summary>
	void UpdateGame();

	/// <summary>
	/// 描画する
	/// </summary>
	void Render();

	/// <summary>
	/// DxLib の描画の設定をする（初期化のときと、画面を作り直したときに呼ぶ）
	/// </summary>
	void SetupDrawState();

	/// <summary>
	/// Screen に予約された変更（解像度・フルスクリーン・垂直同期）を反映する
	/// </summary>
	void ApplyScreenChange();

	bool isInitialized_ = false;
	float fixedTimeAccumulator_ = 0.0f;
	static bool isQuitRequested_;
};
