#include "Engine/Debug/InspectorWindow.h"

#ifdef USE_DEBUG_TOOLS

#include <cstring>
#include <string>
#include <imgui/imgui.h>
#include "Engine/Physics/CollisionLayer.h"
#include "Engine/Scene/Component.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/SavedTransforms.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"

void InspectorWindow::Draw(GameObject* selected, bool* isOpen)
{
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 400.0f, viewport->WorkPos.y + 60.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(390.0f, 620.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("インスペクタ", isOpen))
	{
		ImGui::End();
		return;
	}

	if (selected == nullptr)
	{
		ImGui::TextDisabled("ヒエラルキーで GameObject を選んでください");
		ImGui::End();
		return;
	}

	DrawHeader(selected);

	// コンポーネントごとに折りたたみ見出しを作り、中身は各コンポーネントに任せる
	const auto& components = selected->GetComponents();
	for (size_t i = 0; i < components.size(); ++i)
	{
		Component* component = components[i].get();
		ImGui::PushID(static_cast<int>(i));

		if (ImGui::CollapsingHeader(component->GetTypeName(), ImGuiTreeNodeFlags_DefaultOpen))
		{
			// Transform は無効にできない（Unity と同じ）
			const bool canDisable = dynamic_cast<Transform*>(component) == nullptr;
			if (canDisable)
			{
				bool isEnabled = component->IsEnabled();
				if (ImGui::Checkbox("有効", &isEnabled))
				{
					component->SetEnabled(isEnabled);
				}
			}

			if (component->HasParameters())
			{
				if (canDisable)
				{
					ImGui::SameLine();
				}
				if (ImGui::SmallButton("保存"))
				{
					component->SaveParameters();
				}
				ImGui::SameLine();
				if (ImGui::SmallButton("読込"))
				{
					component->LoadParameters();
				}
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("%s", component->GetParameterFilePath().c_str());
				}
			}

			// Transform は、実行中に動かした値をシーンごとに保存できる
			if (!canDisable)
			{
				DrawTransformSaveButtons(selected);
			}

			ImGui::Indent(4.0f);
			component->OnInspectorGUI();
			ImGui::Unindent(4.0f);
			ImGui::Spacing();
		}

		ImGui::PopID();
	}

	ImGui::Separator();
	if (ImGui::Button("この GameObject を破棄"))
	{
		selected->GetScene()->Destroy(selected);
	}

	ImGui::End();
}

void InspectorWindow::DrawTransformSaveButtons(GameObject* gameObject)
{
	const bool isSaved = SavedTransforms::IsSaved(*gameObject);
	if (ImGui::SmallButton(isSaved ? "保存し直す" : "保存"))
	{
		SavedTransforms::Save(*gameObject);
	}
	if (ImGui::IsItemHovered())
	{
		ImGui::SetTooltip("今の位置・回転・スケールを保存し、次にシーンを読み込んだときも使う\n%s", SavedTransforms::GetFilePath(*gameObject->GetScene()).c_str());
	}
	if (isSaved)
	{
		ImGui::SameLine();
		if (ImGui::SmallButton("保存を消す"))
		{
			SavedTransforms::Remove(*gameObject);
		}
		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("次にシーンを読み込んだときから、コードで決めた値に戻る");
		}
		ImGui::SameLine();
		ImGui::TextDisabled("保存済み");
	}
}

void InspectorWindow::DrawHeader(GameObject* gameObject)
{
	bool isActive = gameObject->IsActiveSelf();
	if (ImGui::Checkbox("##Active", &isActive))
	{
		gameObject->SetActive(isActive);
	}
	ImGui::SameLine();

	// 名前（std::string を直接は渡せないので一旦配列に移す）
	char nameBuffer[128] = {};
	strncpy_s(nameBuffer, gameObject->GetName().c_str(), sizeof(nameBuffer) - 1);
	if (ImGui::InputText("##Name", nameBuffer, sizeof(nameBuffer)))
	{
		gameObject->SetName(nameBuffer);
	}

	// レイヤー（名前の付いたものだけ選べる）
	const int currentLayer = gameObject->GetLayer();
	const std::string currentLabel = std::to_string(currentLayer) + ": " + CollisionLayer::GetName(currentLayer);
	if (ImGui::BeginCombo("レイヤー", currentLabel.c_str()))
	{
		for (int layer = 0; layer < CollisionLayer::LAYER_COUNT; ++layer)
		{
			const std::string& name = CollisionLayer::GetName(layer);
			if (name.empty())
			{
				continue;
			}
			const std::string label = std::to_string(layer) + ": " + name;
			if (ImGui::Selectable(label.c_str(), layer == currentLayer))
			{
				gameObject->SetLayer(layer);
			}
		}
		ImGui::EndCombo();
	}

	ImGui::Text("タグ: %s", gameObject->GetTag().c_str());
	ImGui::Separator();
}

#endif
