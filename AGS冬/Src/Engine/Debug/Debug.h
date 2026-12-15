#pragma once

#include <deque>
#include <string>
#include <vector>
#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"

// ログの種類（ERROR は Windows のマクロと衝突するので ERROR_LOG）
enum class LOG_TYPE
{
	INFO,
	WARNING,
	ERROR_LOG,
};

// ログ 1 件
struct LogEntry
{
	LOG_TYPE type = LOG_TYPE::INFO;
	std::string message;
	int frame = 0;
};

// ログ出力とデバッグ用の線（Unity の Debug 相当）
// ログは Visual Studio の出力ウィンドウと ImGui のログウィンドウに出る。
// 線は USE_DEBUG_TOOLS が無効なら何もしない。
class Debug
{
public:
	/// <summary>
	/// 普通のログ
	/// </summary>
	/// <param name="message">内容（UTF-8）</param>
	static void Log(const std::string& message);

	/// <summary>
	/// 警告のログ
	/// </summary>
	/// <param name="message">内容（UTF-8）</param>
	static void LogWarning(const std::string& message);

	/// <summary>
	/// エラーのログ
	/// </summary>
	/// <param name="message">内容（UTF-8）</param>
	static void LogError(const std::string& message);

	/// <summary>
	/// 線を描く（duration 秒のあいだ残る。0 なら 1 フレーム）
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="end">終点</param>
	/// <param name="color">色</param>
	/// <param name="duration">残す時間（秒）</param>
	static void DrawLine(const Vector3& start, const Vector3& end, const Color& color = Color::WHITE, float duration = 0.0f);

	/// <summary>
	/// 始点から向きの分だけ線を描く
	/// </summary>
	/// <param name="start">始点</param>
	/// <param name="direction">向きと長さ</param>
	/// <param name="color">色</param>
	/// <param name="duration">残す時間（秒）</param>
	static void DrawRay(const Vector3& start, const Vector3& direction, const Color& color = Color::WHITE, float duration = 0.0f);

	/// <summary>
	/// ログの一覧（古い順）
	/// </summary>
	/// <returns>ログの一覧（古い順）</returns>
	static const std::deque<LogEntry>& GetLogs();

	/// <summary>
	/// ログを全部消す
	/// </summary>
	static void ClearLogs();

	/// <summary>
	/// 種類ごとのログの数
	/// </summary>
	/// <param name="type">種類</param>
	/// <returns>種類ごとのログの数</returns>
	static int GetLogCount(LOG_TYPE type);

	/// <summary>
	/// 線の残り時間を減らし、時間切れのものを消す（ゲームを 1 フレーム進める前に呼ぶ）
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	static void UpdateLines(float deltaTime);

	/// <summary>
	/// たまっている線を描く
	/// </summary>
	static void RenderLines();

private:
	// 残す線
	struct DebugLine
	{
		Vector3 start;
		Vector3 end;
		Color color;
		float remainingTime = 0.0f;
	};

	// ログの上限（古いものから消える）
	static constexpr size_t MAX_LOG_COUNT = 1000;

	/// <summary>
	/// ログを足す
	/// </summary>
	/// <param name="type">種類</param>
	/// <param name="message">内容</param>
	static void AddLog(LOG_TYPE type, const std::string& message);

	static std::deque<LogEntry> logs_;
	static std::vector<DebugLine> lines_;
};
