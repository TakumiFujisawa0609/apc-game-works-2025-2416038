#pragma once

#include <nlohmann/json_fwd.hpp>
#include "Engine/Core/Screen.h"

// フレームレートの決め方
enum class FRAME_RATE_MODE
{
	VARIABLE,	// 可変（上限なし。垂直同期が有効ならモニターのリフレッシュレートまで）
	FIXED,		// 固定（上限のフレームレートで止める）
};

// プレイヤーが変えられる設定（ゲームの調整値 Parameters とは別物。こちらは遊ぶ人ごとの好み）
// 値を持つだけのデータ。読み書きと反映は SettingsManager が行う。
// 項目を足すときは、ここに変数を足し、ToJson / FromJson と SettingsManager::Apply、設定画面の項目を足す。
struct GameSettings
{
	// 選べる上限のフレームレート
	static constexpr int FRAME_RATE_LIMITS[] = { 30, 60, 120, 144, 240 };

	// 視野角の範囲（度）
	static constexpr float MIN_FIELD_OF_VIEW = 40.0f;
	static constexpr float MAX_FIELD_OF_VIEW = 100.0f;

	// カメラ感度の範囲（倍率）
	static constexpr float MIN_CAMERA_SENSITIVITY = 0.1f;
	static constexpr float MAX_CAMERA_SENSITIVITY = 3.0f;

	// サウンド
	float masterVolume = 1.0f;							// 全体の音量（0〜1）
	float bgmVolume = 0.6f;								// BGM の音量（0〜1）
	float seVolume = 0.8f;								// 効果音の音量（0〜1）

	// 画面
	bool isFullScreen = false;							// フルスクリーンか
	Resolution resolution;								// 解像度
	bool isVSync = true;								// 垂直同期を待つか
	FRAME_RATE_MODE frameRateMode = FRAME_RATE_MODE::VARIABLE;	// フレームレートの決め方
	int frameRateLimit = 60;							// 固定のときの上限

	// カメラ
	float fieldOfView = 60.0f;							// 視野角（度）
	float cameraSensitivity = 1.0f;						// 視点を動かす速さ（倍率）
	bool isInvertY = false;								// 上下を反転するか

	/// <summary>
	/// 実際に使う上限のフレームレート
	/// </summary>
	/// <returns>上限（0 なら上限なし）</returns>
	int GetTargetFrameRate() const;

	/// <summary>
	/// 範囲外の値を直す（ファイルを手で書き換えられても困らないように）
	/// </summary>
	void Validate();

	/// <summary>
	/// JSON にする
	/// </summary>
	/// <param name="json">書き込む先</param>
	void ToJson(nlohmann::json& json) const;

	/// <summary>
	/// JSON から読む（無い項目は今の値のまま。古いファイルや項目を足した後でも読めるように）
	/// </summary>
	/// <param name="json">読む元</param>
	void FromJson(const nlohmann::json& json);
};
