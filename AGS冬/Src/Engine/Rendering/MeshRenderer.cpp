#include "Engine/Rendering/MeshRenderer.h"

#include <algorithm>
#include <cstring>
#include <string>
#include "Engine/Animation/Animator.h"
#include "Engine/Core/Resources.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/Mesh.h"
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Rendering/Model.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

MeshRenderer::MeshRenderer(const std::string& modelPath)
{
	if (!modelPath.empty())
	{
		SetModel(modelPath);
	}
}

MeshRenderer::~MeshRenderer()
{
}

const char* MeshRenderer::GetTypeName() const
{
	return "MeshRenderer";
}

Bounds MeshRenderer::GetBounds() const
{
	const Mesh* mesh = GetDrawMesh();
	if (mesh == nullptr)
	{
		return Bounds();
	}
	Vector3 axes[3];
	Vector3 position;
	ComputeAxes(axes, position);
	return mesh->GetBounds().Transformed(axes[0], axes[1], axes[2], position);
}

void MeshRenderer::CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue)
{
	const Mesh* mesh = GetDrawMesh();
	if (mesh == nullptr || materials_.empty())
	{
		return;
	}
	Vector3 axes[3];
	Vector3 position;
	ComputeAxes(axes, position);
	const MATRIX matrix = Graphics::MakeMatrix(axes[0], axes[1], axes[2], position);

	// サブメッシュ（マテリアル）ごとに命令を分ける。半透明のマテリアルだけ奥から描く列に入る
	const int lastMaterial = static_cast<int>(materials_.size()) - 1;
	for (int i = 0; i < mesh->GetSubMeshCount(); ++i)
	{
		queue.Add(*mesh, i, materials_[(std::min)(i, lastMaterial)], matrix, worldBounds.GetCenter());
	}
}

void MeshRenderer::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	if (editingPath_[0] == '\0' && !modelPath_.empty())
	{
		strncpy_s(editingPath_, modelPath_.c_str(), _TRUNCATE);
	}
	ImGui::InputText("モデル", editingPath_, sizeof(editingPath_));
	ImGui::SameLine();
	if (ImGui::Button("読込"))
	{
		SetModel(editingPath_);
	}
	if (model_ == nullptr)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "モデルがありません");
	}
	else
	{
		const Mesh& mesh = model_->GetMesh();
		ImGui::Text("頂点 %d / 三角形 %d / マテリアル %d",
			static_cast<int>(mesh.GetVertices().size()), mesh.GetTriangleCount(), model_->GetMaterialCount());
	}

	if (ImGui::ColorEdit4("色", &color_.r))
	{
		SetColor(color_);
	}
	ImGui::DragFloat("読み込み時の拡大率", &importScale_, 0.001f, 0.0001f, 100.0f, "%.4f");
	ImGui::DragFloat3("読み込み時の回転", &importEulerAngles_.x, 1.0f);

	for (size_t i = 0; i < materials_.size(); ++i)
	{
		const std::string label = "マテリアル " + std::to_string(i);
		materials_[i].DrawInspector(label.c_str());
	}
#endif
}

bool MeshRenderer::SetModel(const std::string& modelPath)
{
	modelPath_ = modelPath;
#ifdef USE_DEBUG_TOOLS
	strncpy_s(editingPath_, modelPath_.c_str(), _TRUNCATE);
#endif
	materials_.clear();
	model_ = Resources::LoadModel(modelPath);
	if (model_ == nullptr)
	{
		return false;
	}

	// モデルのマテリアルごとに、Standard シェーダーのマテリアルを作る
	const int materialCount = (std::max)(model_->GetMaterialCount(), 1);
	Shader* shader = Shader::Find(Shader::STANDARD);
	for (int i = 0; i < materialCount; ++i)
	{
		Material material(shader);
		const int texture = model_->GetMaterialTexture(i);
		if (texture != -1)
		{
			material.SetTexture(Material::MAIN_TEXTURE, texture);
		}
		materials_.push_back(material);
	}
	ApplyColor();
	return true;
}

const std::string& MeshRenderer::GetModelPath() const
{
	return modelPath_;
}

bool MeshRenderer::HasModel() const
{
	return model_ != nullptr;
}

const Model* MeshRenderer::GetModel() const
{
	return model_;
}

void MeshRenderer::SetColor(const Color& color)
{
	color_ = color;
	ApplyColor();
}

Color MeshRenderer::GetColor() const
{
	return color_;
}

void MeshRenderer::SetImportScale(float importScale)
{
	importScale_ = importScale;
}

float MeshRenderer::GetImportScale() const
{
	return importScale_;
}

void MeshRenderer::SetImportRotation(const Vector3& eulerAngles)
{
	importEulerAngles_ = eulerAngles;
}

Vector3 MeshRenderer::GetImportRotation() const
{
	return importEulerAngles_;
}

int MeshRenderer::GetMaterialCount() const
{
	return static_cast<int>(materials_.size());
}

Material& MeshRenderer::GetMaterial(int index)
{
	static Material emptyMaterial;
	if (materials_.empty())
	{
		return emptyMaterial;
	}
	return materials_[(std::clamp)(index, 0, static_cast<int>(materials_.size()) - 1)];
}

void MeshRenderer::SetShader(const std::string& shaderName)
{
	Shader* shader = Shader::Find(shaderName);
	for (Material& material : materials_)
	{
		material.SetShader(shader);
	}
}

void MeshRenderer::ApplyColor()
{
	if (model_ == nullptr)
	{
		return;
	}
	for (size_t i = 0; i < materials_.size(); ++i)
	{
		const Color source = model_->GetMaterialColor(static_cast<int>(i));
		const Color color(source.r * color_.r, source.g * color_.g, source.b * color_.b, source.a * color_.a);
		Material& material = materials_[i];
		material.SetColor(Material::BASE_COLOR, color);
		material.SetTransparent(color.a < 1.0f);
	}
}

void MeshRenderer::ComputeAxes(Vector3 (&outAxes)[3], Vector3& outPosition) const
{
	// モデルの座標 → ワールドの行列：
	//   ワールド = 位置 + 回転 × (スケール ⊙ (読み込み時の回転 × (読み込み時の拡大率 × モデル座標)))
	const Transform* transform = GetTransform();
	const Quaternion rotation = transform->GetRotation();
	const Vector3 scale = transform->GetLossyScale();
	const Quaternion importRotation = Quaternion::Euler(importEulerAngles_);
	outAxes[0] = Vector3::RIGHT;
	outAxes[1] = Vector3::UP;
	outAxes[2] = Vector3::FORWARD;
	for (Vector3& axis : outAxes)
	{
		axis = rotation * Vector3::Scale(scale, importRotation * (axis * importScale_));
	}
	outPosition = transform->GetPosition();
}

const Mesh* MeshRenderer::GetDrawMesh() const
{
	if (model_ == nullptr)
	{
		return nullptr;
	}
	// Animator が付いていれば、アニメーションさせた形を描く
	if (const Animator* animator = GetComponent<Animator>())
	{
		if (const Mesh* animatedMesh = animator->GetMesh())
		{
			return animatedMesh;
		}
	}
	return &model_->GetMesh();
}
