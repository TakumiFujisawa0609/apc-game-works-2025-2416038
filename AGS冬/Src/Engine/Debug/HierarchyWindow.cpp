#include "Engine/Debug/HierarchyWindow.h"

#ifdef USE_DEBUG_TOOLS

#include <imgui/imgui.h>
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"

namespace
{
	/// <summary>
	/// 名前の絞り込み（入力欄の中身はフレームをまたいで残す）
	/// </summary>
	/// <returns>名前の絞り込み（入力欄の中身はフレームをまたいで残す）</returns>
	ImGuiTextFilter& GetFilter()
	{
		static ImGuiTextFilter filter;
		return filter;
	}
}

void HierarchyWindow::Draw(Scene* scene, GameObject*& selected, bool* isOpen)
{
	ImGui::SetNextWindowPos(ImVec2(10.0f, 30.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300.0f, 360.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("ヒエラルキー", isOpen))
	{
		ImGui::End();
		return;
	}

	if (scene == nullptr)
	{
		ImGui::TextDisabled("シーンがありません");
		ImGui::End();
		return;
	}

	ImGui::TextDisabled("%s", scene->GetName().c_str());
	ImGuiTextFilter& filter = GetFilter();
	filter.Draw("検索", -50.0f);
	ImGui::Separator();

	ImGui::BeginChild("Tree");
	if (filter.IsActive())
	{
		// 絞り込み中は親子を無視して一覧で出す
		for (const auto& gameObject : scene->GetGameObjects())
		{
			if (gameObject->IsDestroyed() || !filter.PassFilter(gameObject->GetName().c_str()))
			{
				continue;
			}
			ImGui::PushID(gameObject.get());
			if (ImGui::Selectable(gameObject->GetName().c_str(), selected == gameObject.get()))
			{
				selected = gameObject.get();
			}
			ImGui::PopID();
		}
	}
	else
	{
		for (const auto& gameObject : scene->GetGameObjects())
		{
			if (!gameObject->IsDestroyed() && gameObject->GetTransform()->GetParent() == nullptr)
			{
				DrawNode(gameObject->GetTransform(), selected);
			}
		}
	}
	ImGui::EndChild();

	ImGui::End();
}

void HierarchyWindow::DrawNode(Transform* transform, GameObject*& selected)
{
	GameObject* gameObject = transform->GetGameObject();
	if (gameObject->IsDestroyed())
	{
		return;
	}

	ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (transform->GetChildren().empty())
	{
		flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
	}
	if (selected == gameObject)
	{
		flags |= ImGuiTreeNodeFlags_Selected;
	}

	// 非アクティブなものは薄く表示する
	const bool isInactive = !gameObject->IsActiveInHierarchy();
	if (isInactive)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
	}
	const bool isOpen = ImGui::TreeNodeEx(gameObject, flags, "%s", gameObject->GetName().c_str());
	if (isInactive)
	{
		ImGui::PopStyleColor();
	}

	if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
	{
		selected = gameObject;
	}

	if (isOpen && !transform->GetChildren().empty())
	{
		for (Transform* child : transform->GetChildren())
		{
			DrawNode(child, selected);
		}
		ImGui::TreePop();
	}
}

#endif
