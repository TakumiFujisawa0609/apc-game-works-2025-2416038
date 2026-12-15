#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Engine/Math/Color.h"

class Scene;

// シーンの登録と切り替え（Unity の SceneManager 相当）
// Engine は Game のシーンを知らないので、Main.cpp で作り方（関数）を登録する。
//
// 切り替えの流れ：だんだん暗く → 前のシーンを消す → 新しいシーンの OnPreload（読み込みを頼む）
//   → 裏で読み込む（時間がかかればロード画面を出す。Unity の LoadSceneAsync 相当）→ OnLoad → だんだん明るく
// DxLib は描画や読み込みの関数を別のスレッドから呼べないので、スレッドは使わず DxLib の非同期読み込みを使う。
class SceneManager
{
public:
	using SceneFactory = std::function<std::unique_ptr<Scene>()>;

	// ロード画面を描く関数（progress：読み込みの進み具合 0〜1、elapsed：ロード画面を出してからの秒数）
	using LoadingScreenDrawer = std::function<void(float progress, float elapsed)>;

	/// <summary>
	/// シーンの作り方を登録する
	/// </summary>
	/// <param name="name">シーン名</param>
	/// <param name="factory">シーンを作る関数</param>
	static void RegisterScene(const std::string& name, SceneFactory factory);

	/// <summary>
	/// シーンを読み込む（実際の切り替えはフレームの最後）
	/// </summary>
	/// <param name="name">シーン名</param>
	static void LoadScene(const std::string& name);

	/// <summary>
	/// フェードしながらシーンを読み込む（だんだん暗く → 切り替え → だんだん明るく）
	/// フェード中にもう一度呼んでも無視する。
	/// </summary>
	/// <param name="name">シーン名</param>
	/// <param name="fadeDuration">暗くなる（明るくなる）のにかける時間（秒）</param>
	/// <param name="fadeColor">フェードの色</param>
	static void LoadScene(const std::string& name, float fadeDuration, const Color& fadeColor = Color::BLACK);

	/// <summary>
	/// 切り替えている途中か（フェード中・読み込み中。メニューの入力を受け付けないときに使う）
	/// </summary>
	/// <returns>切り替えている途中なら true</returns>
	static bool IsTransitioning();

	/// <summary>
	/// 読み込み中か（前のシーンを消してから、新しいシーンの OnLoad を呼ぶまで）
	/// </summary>
	/// <returns>読み込み中なら true</returns>
	static bool IsLoading();

	/// <summary>
	/// ロード画面の描き方を登録する（Engine はゲームの見た目を知らないので、Main.cpp で登録する）
	/// 読み込みがすぐ終わるときは出さない。登録しなければ、フェードの色の画面のまま待つ。
	/// </summary>
	/// <param name="drawer">ロード画面を描く関数</param>
	static void SetLoadingScreen(LoadingScreenDrawer drawer);

	/// <summary>
	/// 今のシーンを読み直す
	/// </summary>
	static void ReloadActiveScene();

	/// <summary>
	/// 今のシーン
	/// </summary>
	/// <returns>今のシーン</returns>
	static Scene* GetActiveScene();

	/// <summary>
	/// 登録されているシーン名の一覧
	/// </summary>
	/// <returns>登録されているシーン名の一覧</returns>
	static std::vector<std::string> GetSceneNames();

	/// <summary>
	/// フェードを進める（Application が毎フレーム呼ぶ）
	/// </summary>
	/// <param name="deltaTime">経過時間（秒。一時停止の影響を受けない時間）</param>
	static void UpdateTransition(float deltaTime);

	/// <summary>
	/// フェードを描く（Application が UI の後に呼ぶ）
	/// </summary>
	static void RenderTransition();

	/// <summary>
	/// 予約されたシーン切り替えを行う（Application がフレームの最後に呼ぶ）
	/// 前のシーンを消して読み込みを始める・読み終えたシーンを組み立てる、のどちらかを行う。
	/// </summary>
	static void ProcessPendingLoad();

	/// <summary>
	/// 今のシーンを閉じる（Application が終了時に呼ぶ）
	/// </summary>
	static void UnloadActiveScene();

private:
	// 切り替えの状態
	enum class TRANSITION_STATE
	{
		NONE,		// 切り替えていない
		FADE_OUT,	// だんだん暗くしている
		LOADING,	// 読み込んでいる（画面はフェードの色のまま）
		FADE_IN,	// だんだん明るくしている
	};

	// 読み込みがこれより長くかかったら、ロード画面を出す（秒。すぐ終わるときにちらつかせない）
	static constexpr float LOADING_SCREEN_DELAY = 0.25f;

	// ロード画面を出したら、少なくともこの時間は出しておく（秒。一瞬だけ映って消えるのを防ぐ）
	static constexpr float LOADING_SCREEN_MIN_TIME = 0.6f;

	/// <summary>
	/// 前のシーンを消して、新しいシーンの読み込みを始める
	/// </summary>
	static void BeginLoad();

	/// <summary>
	/// 読み終えたシーンを組み立てて、今のシーンにする
	/// </summary>
	static void ActivateLoadedScene();

	static std::map<std::string, SceneFactory> factories_;
	static std::unique_ptr<Scene> activeScene_;
	static std::string pendingSceneName_;
	static bool hasPendingLoad_;
	static TRANSITION_STATE transitionState_;
	static std::string transitionSceneName_;
	static float fadeDuration_;
	static float fadeAlpha_;
	static Color fadeColor_;
	static std::unique_ptr<Scene> loadingScene_;	// 読み込み中のシーン（OnLoad の前）
	static float loadingTime_;						// 読み込みを始めてからの秒数
	static bool isReadyToActivate_;					// 読み終えて、組み立てられる
	static LoadingScreenDrawer loadingScreen_;
};
