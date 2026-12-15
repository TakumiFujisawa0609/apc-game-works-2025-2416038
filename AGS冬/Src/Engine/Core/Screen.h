#pragma once

#include <vector>

// 解像度 1 つ
struct Resolution
{
	int width = 1280;	// 幅（ピクセル）
	int height = 720;	// 高さ（ピクセル）

	/// <summary>
	/// 同じ解像度か
	/// </summary>
	/// <param name="other">比べる相手</param>
	/// <returns>同じなら true</returns>
	bool operator==(const Resolution& other) const;
};

// 画面の設定（Unity の Screen + QualitySettings.vSyncCount 相当）
// 解像度・フルスクリーン・垂直同期を変えると、DxLib の画面が作り直される。
// 描画の途中で作り直すと壊れるので、Set〜 は「予約」だけにして、Application がフレームの切れ目でまとめて反映する
// （SceneManager::LoadScene と同じ考え方）。
class Screen
{
public:
	/// <summary>
	/// 画面の幅
	/// </summary>
	/// <returns>幅（ピクセル）</returns>
	static int GetWidth();

	/// <summary>
	/// 画面の高さ
	/// </summary>
	/// <returns>高さ（ピクセル）</returns>
	static int GetHeight();

	/// <summary>
	/// フルスクリーンか
	/// </summary>
	/// <returns>フルスクリーンなら true</returns>
	static bool IsFullScreen();

	/// <summary>
	/// 垂直同期を待つか
	/// </summary>
	/// <returns>待つなら true</returns>
	static bool IsVSync();

	/// <summary>
	/// 解像度とフルスクリーンを変える（次のフレームの切れ目で反映する）
	/// </summary>
	/// <param name="resolution">解像度</param>
	/// <param name="isFullScreen">フルスクリーンにするか</param>
	static void SetResolution(const Resolution& resolution, bool isFullScreen);

	/// <summary>
	/// 垂直同期を待つかを変える（次のフレームの切れ目で反映する）
	/// </summary>
	/// <param name="isVSync">待つなら true</param>
	static void SetVSync(bool isVSync);

	/// <summary>
	/// 選べる解像度の一覧（16:9 のよく使う大きさのうち、モニターに収まるもの。小さい順）
	/// </summary>
	/// <returns>解像度の一覧</returns>
	static std::vector<Resolution> GetResolutions();

	/// <summary>
	/// モニター（デスクトップ）の解像度
	/// </summary>
	/// <returns>解像度</returns>
	static Resolution GetDesktopResolution();

private:
	// 反映を Application だけに許す
	friend class Application;

	// 画面の状態 1 つ分
	struct State
	{
		Resolution resolution;		// 解像度
		bool isFullScreen = false;	// フルスクリーンか
		bool isVSync = true;		// 垂直同期を待つか
	};

	/// <summary>
	/// 起動時の状態を設定する（DxLib を初期化する前に Application が呼ぶ）
	/// </summary>
	/// <param name="resolution">解像度</param>
	/// <param name="isFullScreen">フルスクリーンか</param>
	/// <param name="isVSync">垂直同期を待つか</param>
	static void Setup(const Resolution& resolution, bool isFullScreen, bool isVSync);

	/// <summary>
	/// 予約された変更があるか
	/// </summary>
	/// <returns>あれば true</returns>
	static bool HasPendingChange();

	/// <summary>
	/// 予約された状態を受け取り、今の状態にする
	/// </summary>
	/// <param name="outPrevious">変更前の状態</param>
	/// <returns>変更後の状態</returns>
	static State TakePendingChange(State& outPrevious);

	static State current_;
	static State pending_;
	static bool hasPendingChange_;
};
