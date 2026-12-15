#include "Engine/Debug/LogWindow.h"

#ifdef USE_DEBUG_TOOLS

#include <string>
#include <imgui/imgui.h>
#include "Engine/Debug/Debug.h"

bool LogWindow::showInfo_ = true;
bool LogWindow::showWarning_ = true;
bool LogWindow::showError_ = true;
bool LogWindow::isAutoScroll_ = true;

void LogWindow::Draw(bool* isOpen)
{
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 320.0f, viewport->WorkPos.y + viewport->WorkSize.y - 210.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(620.0f, 200.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("ログ", isOpen))
	{
		ImGui::End();
		return;
	}

	static ImGuiTextFilter filter;

	if (ImGui::Button("クリア"))
	{
		Debug::ClearLogs();
	}
	ImGui::SameLine();
	const std::string infoLabel = "情報 (" + std::to_string(Debug::GetLogCount(LOG_TYPE::INFO)) + ")";
	const std::string warningLabel = "警告 (" + std::to_string(Debug::GetLogCount(LOG_TYPE::WARNING)) + ")";
	const std::string errorLabel = "エラー (" + std::to_string(Debug::GetLogCount(LOG_TYPE::ERROR_LOG)) + ")";
	ImGui::Checkbox(infoLabel.c_str(), &showInfo_);
	ImGui::SameLine();
	ImGui::Checkbox(warningLabel.c_str(), &showWarning_);
	ImGui::SameLine();
	ImGui::Checkbox(errorLabel.c_str(), &showError_);
	ImGui::SameLine();
	ImGui::Checkbox("自動スクロール", &isAutoScroll_);
	filter.Draw("検索", 200.0f);
	ImGui::Separator();

	ImGui::BeginChild("LogScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
	for (const LogEntry& entry : Debug::GetLogs())
	{
		if ((entry.type == LOG_TYPE::INFO && !showInfo_)
			|| (entry.type == LOG_TYPE::WARNING && !showWarning_)
			|| (entry.type == LOG_TYPE::ERROR_LOG && !showError_))
		{
			continue;
		}
		if (!filter.PassFilter(entry.message.c_str()))
		{
			continue;
		}

		ImVec4 color = ImVec4(0.9f, 0.9f, 0.9f, 1.0f);
		if (entry.type == LOG_TYPE::WARNING) { color = ImVec4(1.0f, 0.85f, 0.3f, 1.0f); }
		if (entry.type == LOG_TYPE::ERROR_LOG) { color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f); }
		ImGui::TextColored(color, "[%6d] %s", entry.frame, entry.message.c_str());
	}
	if (isAutoScroll_ && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
	{
		ImGui::SetScrollHereY(1.0f);
	}
	ImGui::EndChild();

	ImGui::End();
}

#endif
