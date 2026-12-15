#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

// シェーダーウィンドウ（読み込んだシェーダーの一覧・コンパイルエラー・読み直し）
class ShaderWindow
{
public:
	/// <summary>
	/// ウィンドウを描く
	/// </summary>
	/// <param name="isOpen">ウィンドウを開いているか（× で false になる）</param>
	static void Draw(bool* isOpen);

	/// <summary>
	/// .vso / .pso が書き換わったら自動で読み直すか（DebugManager が毎フレーム見る）
	/// </summary>
	/// <returns>.vso / .pso が書き換わったら自動で読み直すなら true</returns>
	static bool IsAutoReload();

private:
	static bool isAutoReload_;
};

#endif
