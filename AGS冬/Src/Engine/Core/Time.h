#pragma once

// 時間の管理（Unity の Time 相当）
class Time
{
public:
	/// <summary>
	/// 前フレームからの経過時間（秒、timeScale 適用後）
	/// </summary>
	/// <returns>前フレームからの経過時間（秒、timeScale 適用後）</returns>
	static float GetDeltaTime();

	/// <summary>
	/// 前フレームからの経過時間（秒、timeScale 適用前）
	/// </summary>
	/// <returns>前フレームからの経過時間（秒、timeScale 適用前）</returns>
	static float GetUnscaledDeltaTime();

	/// <summary>
	/// FixedUpdate の間隔（秒）
	/// </summary>
	/// <returns>FixedUpdate の間隔（秒）</returns>
	static float GetFixedDeltaTime();

	/// <summary>
	/// FixedUpdate の間隔を設定する
	/// </summary>
	/// <param name="fixedDeltaTime">間隔（秒）</param>
	static void SetFixedDeltaTime(float fixedDeltaTime);

	/// <summary>
	/// 時間の進む速さ
	/// </summary>
	/// <returns>時間の進む速さ</returns>
	static float GetTimeScale();

	/// <summary>
	/// 時間の進む速さを設定する（0 で停止、1 で通常）
	/// </summary>
	/// <param name="timeScale">倍率</param>
	static void SetTimeScale(float timeScale);

	/// <summary>
	/// ゲーム開始からの時間（秒、timeScale 適用後）
	/// </summary>
	/// <returns>ゲーム開始からの時間（秒、timeScale 適用後）</returns>
	static float GetTime();

	/// <summary>
	/// ゲーム開始からの時間（秒、timeScale 適用前）
	/// </summary>
	/// <returns>ゲーム開始からの時間（秒、timeScale 適用前）</returns>
	static float GetUnscaledTime();

	/// <summary>
	/// 経過フレーム数
	/// </summary>
	/// <returns>経過フレーム数</returns>
	static int GetFrameCount();

	/// <summary>
	/// 経過時間を測る（Application が毎フレーム最初に呼ぶ）
	/// </summary>
	static void Update();

	/// <summary>
	/// このフレームの経過時間を置き換える（Update の後に呼ぶ。一時停止中は 0、コマ送りは固定値）
	/// </summary>
	/// <param name="unscaledDeltaTime">置き換える経過時間（秒、timeScale 適用前）</param>
	static void OverrideDeltaTime(float unscaledDeltaTime);

	/// <summary>
	/// 1 秒あたりのフレーム数の上限を設定する（Unity の Application.targetFrameRate 相当）
	/// </summary>
	/// <param name="frameRate">上限（0 以下なら上限なし）</param>
	static void SetTargetFrameRate(int frameRate);

	/// <summary>
	/// 1 秒あたりのフレーム数の上限
	/// </summary>
	/// <returns>上限（0 なら上限なし）</returns>
	static int GetTargetFrameRate();

	/// <summary>
	/// 上限を超えないよう、このフレームの残り時間だけ待つ（Application が画面を切り替えた後に呼ぶ）
	/// </summary>
	static void WaitForTargetFrameRate();

private:
	// 1 フレームの経過時間の上限（ブレークポイント後に吹き飛ばないように）
	static constexpr float MAX_DELTA_TIME = 0.1f;

	static float deltaTime_;
	static float unscaledDeltaTime_;
	static float fixedDeltaTime_;
	static float timeScale_;
	static float time_;
	static float unscaledTime_;
	static int frameCount_;
	static long long previousCount_;
	static int targetFrameRate_;
};
