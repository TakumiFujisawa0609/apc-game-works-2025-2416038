#pragma once

#include "Game/Settings/GameSettings.h"

struct ApplicationSettings;

// プレイヤーの設定の読み書きと反映（設定の本体はここに 1 つだけ）
// 設定画面は Get で今の値を読み、変えた値を Apply に渡す。Apply が Engine の各機能（Screen・Time・AudioMixer）に反映する。
// カメラの視野角・感度のように毎フレーム使う値は、使う側が Get で読みに来る（通知の仕組みを持たずに済み、壊れにくい）。
// 保存するファイル：Saved/Settings.json（キーの割り当ても同じファイルに入れる）
class SettingsManager
{
public:
	// 保存するファイル
	static constexpr const char* FILE_PATH = "Saved/Settings.json";

	/// <summary>
	/// ファイルから読み込む（無ければ初期値のまま）。DxLib を初期化する前に呼んでよい
	/// </summary>
	static void Load();

	/// <summary>
	/// ファイルに書き込む
	/// </summary>
	/// <returns>書けたか</returns>
	static bool Save();

	/// <summary>
	/// 今の設定
	/// </summary>
	/// <returns>設定</returns>
	static const GameSettings& Get();

	/// <summary>
	/// 設定を変えて反映する（保存はしない。設定画面を閉じるときに Save を呼ぶ）
	/// </summary>
	/// <param name="settings">新しい設定</param>
	static void Apply(const GameSettings& settings);

	/// <summary>
	/// 起動時の設定に、読み込んだ画面の設定を入れる
	/// </summary>
	/// <param name="outSettings">起動時の設定</param>
	static void FillApplicationSettings(ApplicationSettings& outSettings);

	/// <summary>
	/// 起動した後に、画面以外の設定（音量など）を反映する
	/// </summary>
	static void ApplyAfterStartup();

private:
	/// <summary>
	/// 音量を反映する
	/// </summary>
	static void ApplyAudio();

	static GameSettings settings_;
};
