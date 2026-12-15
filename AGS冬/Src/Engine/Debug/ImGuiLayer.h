#pragma once

#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS

// Dear ImGui と DxLib（Direct3D 11）をつなぐ
// DxLib の D3D11 デバイスを ImGui の DX11 バックエンドに渡し、ウィンドウメッセージを横取りして ImGui に渡す。
class ImGuiLayer
{
public:
	/// <summary>
	/// 初期化する（DxLib_Init の後に呼ぶ）
	/// </summary>
	/// <returns>成功したか</returns>
	static bool Initialize();

	/// <summary>
	/// 後片付け（DxLib_End の前に呼ぶ）
	/// </summary>
	static void Finalize();

	/// <summary>
	/// ImGui のフレームを始める
	/// </summary>
	static void BeginFrame();

	/// <summary>
	/// ImGui を DxLib の裏画面に描く（ScreenFlip の直前に呼ぶ）
	/// </summary>
	static void EndFrame();

	/// <summary>
	/// 初期化済みか
	/// </summary>
	/// <returns>初期化済みなら true</returns>
	static bool IsInitialized();

	/// <summary>
	/// 画面を作り直す前に呼ぶ（DX11 バックエンドを外す。DxLib がデバイスを作り直しても古いものを使わないように）
	/// </summary>
	static void OnBeforeScreenChange();

	/// <summary>
	/// 画面を作り直した後に呼ぶ（今の DxLib のデバイスで DX11 バックエンドを付け直す）
	/// </summary>
	static void OnAfterScreenChange();

private:
	// 日本語を表示するためのフォント（無ければ ImGui の既定フォント）
	static constexpr const char* FONT_PATH = "C:/Windows/Fonts/meiryo.ttc";

	// フォントの大きさ（ピクセル）
	static constexpr float FONT_SIZE = 18.0f;

	static bool isInitialized_;
};

#endif
