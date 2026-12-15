#include "Game/Stage/PanelGrid.h"

#include <cmath>
#include <string>
#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Physics/BoxCollider.h"
#include "Engine/Rendering/PrimitiveRenderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Transform.h"
#include "Game/Stage/Panel.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	/// <summary>
	/// 色を JSON の配列にする
	/// </summary>
	/// <param name="color">色</param>
	/// <returns>[r, g, b]</returns>
	nlohmann::json ToJsonColor(const Color& color)
	{
		return nlohmann::json::array({ color.r, color.g, color.b });
	}

	/// <summary>
	/// JSON の配列から色を読む（形が違えばそのまま）
	/// </summary>
	/// <param name="json">読む値</param>
	/// <param name="color">読み込む先</param>
	void FromJsonColor(const nlohmann::json& json, Color& color)
	{
		if (json.is_array() && json.size() >= 3)
		{
			color = Color(json[0].get<float>(), json[1].get<float>(), json[2].get<float>());
		}
	}
}

PanelGrid* PanelGrid::Create(Scene& scene, int layer)
{
	GameObject* root = scene.CreateGameObject("Panel Grid");
	std::vector<Panel*> panels;
	for (int row = 0; row < SIZE; ++row)
	{
		for (int column = 0; column < SIZE; ++column)
		{
			const int index = row * SIZE + column;
			GameObject* panelObject = scene.CreateGameObject("Panel " + std::to_string(index));
			panelObject->SetLayer(layer);
			Transform* transform = panelObject->GetTransform();
			transform->SetParent(root->GetTransform(), false);

			// 上面がちょうど y = 0 になるように、厚さの半分だけ下げる
			const float x = (static_cast<float>(column) - 1.0f) * SPACING;
			const float z = (static_cast<float>(row) - 1.0f) * SPACING;
			transform->SetPosition(Vector3(x, -PANEL_THICKNESS * 0.5f, z));
			transform->SetLocalScale(Vector3(PANEL_SIZE, PANEL_THICKNESS, PANEL_SIZE));

			// Panel の Awake が見た目と当たり判定を探すので、先に付けておく
			panelObject->AddComponent<PrimitiveRenderer>(PRIMITIVE_TYPE::CUBE);
			panelObject->AddComponent<BoxCollider>();
			panels.push_back(panelObject->AddComponent<Panel>(index));
		}
	}
	return root->AddComponent<PanelGrid>(panels);
}

PanelGrid::PanelGrid(const std::vector<Panel*>& panels)
	: panels_(panels)
{
}

const char* PanelGrid::GetTypeName() const
{
	return "PanelGrid";
}

void PanelGrid::Awake()
{
	LoadParameters();
}

void PanelGrid::Update()
{
	// 共通の見た目は毎フレーム配る（ImGui で変えた値がすぐ全部のパネルに反映される）
	for (Panel* panel : panels_)
	{
		panel->SetAppearance(idleColorA_, idleColorB_, brightness_ * brightnessScale_, pixelCount_, danger_);
	}
}

void PanelGrid::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	if (ImGui::TreeNodeEx("見た目", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::ColorEdit3("模様の色 1", &idleColorA_.r);
		ImGui::ColorEdit3("模様の色 2", &idleColorB_.r);
		ImGui::SliderFloat("明るさ", &brightness_, 0.0f, 4.0f);
		ImGui::SliderFloat("画素の数", &pixelCount_, 8.0f, 160.0f, "%.0f");
		ImGui::SliderFloat("危険の色合い", &danger_, 0.0f, 1.0f);
		ImGui::TreePop();
	}
	if (ImGui::TreeNodeEx("テスト", ImGuiTreeNodeFlags_DefaultOpen))
	{
		// 3×3 のボタン（上が奥）。押すと落とす / 戻す
		for (int row = SIZE - 1; row >= 0; --row)
		{
			for (int column = 0; column < SIZE; ++column)
			{
				Panel* panel = GetPanel(column, row);
				ImGui::PushID(panel->GetIndex());
				const std::string label = std::to_string(panel->GetIndex()) + (panel->IsSolid() ? " 落とす" : " 戻す");
				if (ImGui::Button(label.c_str(), ImVec2(80.0f, 0.0f)))
				{
					if (panel->IsSolid())
					{
						panel->Drop();
					}
					else
					{
						panel->Restore();
					}
				}
				ImGui::PopID();
				if (column < SIZE - 1)
				{
					ImGui::SameLine();
				}
			}
		}
		if (ImGui::Button("全部に警告 (2 秒)"))
		{
			for (Panel* panel : panels_)
			{
				panel->ShowWarning(Color(1.0f, 0.25f, 0.1f), 2.0f);
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("全部戻す"))
		{
			for (Panel* panel : panels_)
			{
				panel->Restore();
			}
		}
		ImGui::TreePop();
	}
#endif
}

bool PanelGrid::HasParameters() const
{
	return true;
}

void PanelGrid::ToJson(nlohmann::json& json) const
{
	json["idleColorA"] = ToJsonColor(idleColorA_);
	json["idleColorB"] = ToJsonColor(idleColorB_);
	json["brightness"] = brightness_;
	json["pixelCount"] = pixelCount_;
}

void PanelGrid::FromJson(const nlohmann::json& json)
{
	if (json.contains("idleColorA"))
	{
		FromJsonColor(json["idleColorA"], idleColorA_);
	}
	if (json.contains("idleColorB"))
	{
		FromJsonColor(json["idleColorB"], idleColorB_);
	}
	brightness_ = json.value("brightness", brightness_);
	pixelCount_ = json.value("pixelCount", pixelCount_);
}

Panel* PanelGrid::GetPanel(int index) const
{
	if (index < 0 || index >= static_cast<int>(panels_.size()))
	{
		return nullptr;
	}
	return panels_[index];
}

Panel* PanelGrid::GetPanel(int column, int row) const
{
	if (column < 0 || column >= SIZE || row < 0 || row >= SIZE)
	{
		return nullptr;
	}
	return GetPanel(row * SIZE + column);
}

int PanelGrid::FindPanelIndex(const Vector3& position) const
{
	// 床の中心からの位置をマス目に直す（すき間はどちらかのマスに入る）
	const Vector3 local = position - GetTransform()->GetPosition();
	const float half = SPACING * SIZE * 0.5f;
	if (Mathf::Abs(local.x) > half || Mathf::Abs(local.z) > half)
	{
		return -1;
	}
	const int column = static_cast<int>(std::floor((local.x + half) / SPACING));
	const int row = static_cast<int>(std::floor((local.z + half) / SPACING));
	const int clampedColumn = column < 0 ? 0 : (column >= SIZE ? SIZE - 1 : column);
	const int clampedRow = row < 0 ? 0 : (row >= SIZE ? SIZE - 1 : row);
	return clampedRow * SIZE + clampedColumn;
}

Vector3 PanelGrid::GetPanelTop(int index) const
{
	const Panel* panel = GetPanel(index);
	return panel != nullptr ? panel->GetTopCenter() : GetTransform()->GetPosition();
}

int PanelGrid::FindNearestSolidPanel(const Vector3& position) const
{
	int bestIndex = -1;
	float bestDistance = Mathf::INFINITY_VALUE;
	for (const Panel* panel : panels_)
	{
		if (!panel->IsSolid())
		{
			continue;
		}
		Vector3 offset = panel->GetTopCenter() - position;
		offset.y = 0.0f;
		const float distance = offset.SqrMagnitude();
		if (distance < bestDistance)
		{
			bestDistance = distance;
			bestIndex = panel->GetIndex();
		}
	}
	return bestIndex >= 0 ? bestIndex : CENTER_INDEX;
}

void PanelGrid::SetDanger(float danger)
{
	danger_ = Mathf::Clamp01(danger);
}

void PanelGrid::SetGlitch(float glitch)
{
	for (Panel* panel : panels_)
	{
		panel->SetGlitch(glitch);
	}
}

void PanelGrid::FlashAll(const Color& color, float duration)
{
	for (Panel* panel : panels_)
	{
		panel->Flash(color, duration);
	}
}

void PanelGrid::SetBrightnessScale(float scale)
{
	brightnessScale_ = Mathf::Max(scale, 0.0f);
}
