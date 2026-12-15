#include "Engine/Debug/Debug.h"

#include <algorithm>
#include <Windows.h>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/TextEncoding.h"
#include "Engine/Core/Time.h"
#include "Engine/Rendering/Gizmos.h"

std::deque<LogEntry> Debug::logs_;
std::vector<Debug::DebugLine> Debug::lines_;

namespace
{
	/// <summary>
	/// UTF-8 の文字列を Visual Studio の出力ウィンドウに出す
	/// </summary>
	/// <param name="text">文字列（UTF-8）</param>
	void OutputToDebugger(const std::string& text)
	{
		OutputDebugStringW(TextEncoding::Utf8ToWide(text).c_str());
	}
}

void Debug::Log(const std::string& message)
{
	AddLog(LOG_TYPE::INFO, message);
}

void Debug::LogWarning(const std::string& message)
{
	AddLog(LOG_TYPE::WARNING, message);
}

void Debug::LogError(const std::string& message)
{
	AddLog(LOG_TYPE::ERROR_LOG, message);
}

void Debug::DrawLine(const Vector3& start, const Vector3& end, const Color& color, float duration)
{
#ifdef USE_DEBUG_TOOLS
	lines_.push_back({ start, end, color, duration });
#endif
}

void Debug::DrawRay(const Vector3& start, const Vector3& direction, const Color& color, float duration)
{
	DrawLine(start, start + direction, color, duration);
}

const std::deque<LogEntry>& Debug::GetLogs()
{
	return logs_;
}

void Debug::ClearLogs()
{
	logs_.clear();
}

int Debug::GetLogCount(LOG_TYPE type)
{
	return static_cast<int>(std::count_if(logs_.begin(), logs_.end(), [type](const LogEntry& entry)
	{
		return entry.type == type;
	}));
}

void Debug::UpdateLines(float deltaTime)
{
	// 前のフレームで描いたものの残り時間を減らす（0 秒の線は 1 回描いたら消える）
	for (DebugLine& line : lines_)
	{
		line.remainingTime -= deltaTime;
	}
	lines_.erase(std::remove_if(lines_.begin(), lines_.end(), [](const DebugLine& line)
	{
		return line.remainingTime < 0.0f;
	}), lines_.end());
}

void Debug::RenderLines()
{
	for (const DebugLine& line : lines_)
	{
		Gizmos::SetColor(line.color);
		Gizmos::DrawLine(line.start, line.end);
	}
}

void Debug::AddLog(LOG_TYPE type, const std::string& message)
{
	const char* prefix = "";
	if (type == LOG_TYPE::WARNING) { prefix = "[Warning] "; }
	if (type == LOG_TYPE::ERROR_LOG) { prefix = "[Error] "; }
	OutputToDebugger(std::string(prefix) + message + "\n");

	logs_.push_back({ type, message, Time::GetFrameCount() });
	while (logs_.size() > MAX_LOG_COUNT)
	{
		logs_.pop_front();
	}
}
