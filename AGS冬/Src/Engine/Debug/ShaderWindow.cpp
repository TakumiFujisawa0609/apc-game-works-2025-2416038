#include "Engine/Debug/ShaderWindow.h"

#ifdef USE_DEBUG_TOOLS

#include <string>
#include <vector>
#include <imgui/imgui.h>
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/Shader.h"

bool ShaderWindow::isAutoReload_ = true;

namespace
{
	// エラーの色
	const ImVec4 ERROR_COLOR = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);

	// 正常の色
	const ImVec4 OK_COLOR = ImVec4(0.4f, 1.0f, 0.5f, 1.0f);
}

void ShaderWindow::Draw(bool* isOpen)
{
	ImGui::SetNextWindowPos(ImVec2(330.0f, 400.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(460.0f, 300.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("シェーダー", isOpen))
	{
		ImGui::End();
		return;
	}

	const std::vector<Shader*> shaders = Shader::GetAll();
	int errorCount = 0;
	for (const Shader* shader : shaders)
	{
		errorCount += shader->HasError() ? 1 : 0;
	}

	ImGui::Checkbox("ビルドしたら自動で読み直す", &isAutoReload_);
	ImGui::SameLine();
	if (ImGui::Button("全部読み直す"))
	{
		Shader::ReloadAll();
	}
	ImGui::Text("読み込み済み %d 個", static_cast<int>(shaders.size()));
	if (errorCount > 0)
	{
		ImGui::SameLine();
		ImGui::TextColored(ERROR_COLOR, "エラー %d 個", errorCount);
	}
	ImGui::SameLine();
	ImGui::TextDisabled("（このフレームのシェーダー描画 %d 回）", Graphics::GetDrawCallCount());
	ImGui::Separator();

	for (Shader* shader : shaders)
	{
		ImGui::PushID(shader);
		const ImVec4 color = shader->HasError() ? ERROR_COLOR : OK_COLOR;
		ImGui::TextColored(color, shader->HasError() ? "×" : "○");
		ImGui::SameLine();
		const std::string label = (shader->IsPostEffect() ? std::string(Shader::POST_EFFECT_FOLDER) : std::string()) + shader->GetName();
		if (ImGui::TreeNode(label.c_str()))
		{
			if (ImGui::SmallButton("読み直す"))
			{
				shader->Reload();
			}
			ImGui::Text("読み込み %d 回目 / 値 %d 個 / テクスチャ %d 枚",
				shader->GetVersion(), static_cast<int>(shader->GetProperties().size()), static_cast<int>(shader->GetTextureSlots().size()));
			ImGui::TextDisabled("頂点: %s", shader->GetVertexPath().c_str());
			ImGui::TextDisabled("ピクセル: %s", shader->GetPixelPath().c_str());
			if (!shader->GetErrorMessage().empty())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, color);
				ImGui::TextWrapped("%s", shader->GetErrorMessage().c_str());
				ImGui::PopStyleColor();
			}
			ImGui::TreePop();
		}
		ImGui::PopID();
	}

	ImGui::Separator();
	ImGui::TextDisabled("HLSL を直してビルド（Ctrl+Shift+B）すると、動かしたまま反映されます");
	ImGui::End();
}

bool ShaderWindow::IsAutoReload()
{
	return isAutoReload_;
}

#endif
