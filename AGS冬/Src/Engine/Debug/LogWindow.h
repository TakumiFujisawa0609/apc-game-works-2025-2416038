#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

// ログウィンドウ（Debug::Log の内容を表示する）
class LogWindow
{
public:
	/// <summary>
	/// ウィンドウを描く
	/// </summary>
	/// <param name="isOpen">ウィンドウを開いているか（× で false になる）</param>
	static void Draw(bool* isOpen);

private:
	static bool showInfo_;
	static bool showWarning_;
	static bool showError_;
	static bool isAutoScroll_;
};

#endif
