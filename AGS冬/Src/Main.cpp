#include <cstring>
#include <memory>
#include <Windows.h>
#include "Engine/Core/Application.h"
#include "Engine/Scene/SceneManager.h"
#include "Game/Scene/GameScene.h"
#include "Game/Scene/TitleScene.h"
#include "Game/Settings/SettingsManager.h"
#include "Game/UI/GameFont.h"
#include "Game/UI/LoadingScreen.h"

namespace
{
	// タイトルを飛ばしてゲームから始めるときのコマンドライン引数（確認・デバッグ用）
	constexpr const char* START_GAME_ARGUMENT = "-game";
}

/// <summary>
/// エントリーポイント
/// Engine と Game をつなぐのはここだけ（Engine は Game を知らない）。
/// </summary>
/// <param name="instance">インスタンスハンドル</param>
/// <param name="previousInstance">未使用</param>
/// <param name="commandLine">コマンドライン（"-game" ならタイトルを飛ばす）</param>
/// <param name="showCommand">表示状態</param>
/// <returns>終了コード</returns>
int WINAPI WinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE previousInstance, _In_ LPSTR commandLine, _In_ int showCommand)
{
	// プレイヤーの設定（解像度・フルスクリーンなど）を読み込んでから画面を作る
	SettingsManager::Load();
	ApplicationSettings settings;
	settings.title = L"9STEP";
	SettingsManager::FillApplicationSettings(settings);

	Application application;
	if (!application.Initialize(settings))
	{
		return -1;
	}
	SettingsManager::ApplyAfterStartup();
	GameFont::Setup();
	LoadingScreen::Register();

	// シーンの登録（Game 側のシーンはここで Engine に教える）。Title → Game → Title の順に切り替わる
	SceneManager::RegisterScene(TitleScene::NAME, []() { return std::make_unique<TitleScene>(); });
	SceneManager::RegisterScene(GameScene::NAME, []() { return std::make_unique<GameScene>(); });
	const bool isStartGame = commandLine != nullptr && std::strstr(commandLine, START_GAME_ARGUMENT) != nullptr;
	SceneManager::LoadScene(isStartGame ? GameScene::NAME : TitleScene::NAME);

	application.Run();
	application.Finalize();
	return 0;
}
