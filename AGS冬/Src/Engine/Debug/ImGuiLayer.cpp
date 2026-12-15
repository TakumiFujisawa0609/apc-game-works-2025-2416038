#include "Engine/Debug/ImGuiLayer.h"

#ifdef USE_DEBUG_TOOLS

#include <filesystem>
#include <DxLib.h>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_dx11.h>
#include <imgui/imgui_impl_win32.h>

// imgui_impl_win32.h ではわざとコメントアウトされているので、自分で宣言する
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool ImGuiLayer::isInitialized_ = false;

namespace
{
	/// <summary>
	/// DxLib のウィンドウメッセージを横取りして ImGui に渡す
	/// </summary>
	/// <param name="window">ウィンドウ</param>
	/// <param name="message">メッセージ</param>
	/// <param name="wParam">付加情報1</param>
	/// <param name="lParam">付加情報2</param>
	/// <returns>ImGui が使ったメッセージなら 0 以外（DxLib に処理させない）</returns>
	LRESULT CALLBACK HookWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		if (ImGui::GetCurrentContext() != nullptr && ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam))
		{
			// ImGui が処理したメッセージは DxLib に渡さない
			SetUseHookWinProcReturnValue(TRUE);
			return 1;
		}
		return 0;
	}
}

bool ImGuiLayer::Initialize()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.IniFilename = "imgui.ini";

	// 日本語フォント（1.92 以降は使う文字だけ自動で読み込まれる）
	std::error_code error;
	if (std::filesystem::exists(FONT_PATH, error))
	{
		io.Fonts->AddFontFromFileTTF(FONT_PATH, FONT_SIZE);
	}

	ImGui::StyleColorsDark();
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowRounding = 6.0f;
	style.FrameRounding = 4.0f;
	style.GrabRounding = 4.0f;
	style.Colors[ImGuiCol_WindowBg].w = 0.92f;

	if (!ImGui_ImplWin32_Init(GetMainWindowHandle()))
	{
		ImGui::DestroyContext();
		return false;
	}

	ID3D11Device* device = static_cast<ID3D11Device*>(const_cast<void*>(GetUseDirect3D11Device()));
	ID3D11DeviceContext* context = static_cast<ID3D11DeviceContext*>(const_cast<void*>(GetUseDirect3D11DeviceContext()));
	if (device == nullptr || context == nullptr || !ImGui_ImplDX11_Init(device, context))
	{
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		return false;
	}

	SetHookWinProc(HookWindowProcedure);
	isInitialized_ = true;
	return true;
}

void ImGuiLayer::Finalize()
{
	if (!isInitialized_)
	{
		return;
	}
	SetHookWinProc(nullptr);
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	isInitialized_ = false;
}

void ImGuiLayer::BeginFrame()
{
	if (!isInitialized_)
	{
		return;
	}
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
}

void ImGuiLayer::EndFrame()
{
	if (!isInitialized_)
	{
		return;
	}
	ImGui::Render();

	// DxLib がためている頂点を先に描き切ってから ImGui を重ねる
	RenderVertex();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	// ImGui が変えた Direct3D の設定を DxLib 用に戻す
	RefreshDxLibDirect3DSetting();
}

bool ImGuiLayer::IsInitialized()
{
	return isInitialized_;
}


void ImGuiLayer::OnBeforeScreenChange()
{
	if (!isInitialized_)
	{
		return;
	}
	ImGui_ImplDX11_Shutdown();
}

void ImGuiLayer::OnAfterScreenChange()
{
	if (!isInitialized_)
	{
		return;
	}
	ID3D11Device* device = static_cast<ID3D11Device*>(const_cast<void*>(GetUseDirect3D11Device()));
	ID3D11DeviceContext* context = static_cast<ID3D11DeviceContext*>(const_cast<void*>(GetUseDirect3D11DeviceContext()));
	if (device == nullptr || context == nullptr || !ImGui_ImplDX11_Init(device, context))
	{
		// 付け直せなければ ImGui は使わない（ゲームは続ける）
		SetHookWinProc(nullptr);
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
		isInitialized_ = false;
	}
}

#endif
