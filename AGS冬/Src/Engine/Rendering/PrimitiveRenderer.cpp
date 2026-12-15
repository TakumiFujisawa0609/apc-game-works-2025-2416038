#include "Engine/Rendering/PrimitiveRenderer.h"

#include <cmath>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Rendering/PrimitiveMesh.h"
#include "Engine/Rendering/Shader.h"
#include "Engine/Scene/Transform.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

PrimitiveRenderer::PrimitiveRenderer(PRIMITIVE_TYPE type, const Color& color)
	: type_(type)
	, material_(Shader::STANDARD)
{
	SetColor(color);
}

PrimitiveRenderer::~PrimitiveRenderer()
{
}

const char* PrimitiveRenderer::GetTypeName() const
{
	return "PrimitiveRenderer";
}

Bounds PrimitiveRenderer::GetBounds() const
{
	const Transform* transform = GetTransform();
	const Vector3 position = transform->GetPosition();
	const Quaternion rotation = transform->GetRotation();
	const Vector3 scale = transform->GetLossyScale();

	switch (type_)
	{
	case PRIMITIVE_TYPE::CUBE:
	{
		// 1×1×1 の箱を、回転・拡大した 3 軸で広げる
		const Bounds unit(Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.5f, 0.5f));
		return unit.Transformed(rotation * Vector3::RIGHT * scale.x, rotation * Vector3::UP * scale.y, rotation * Vector3::FORWARD * scale.z, position);
	}

	case PRIMITIVE_TYPE::SPHERE:
	{
		const float radius = 0.5f * Mathf::Max(Mathf::Abs(scale.x), Mathf::Max(Mathf::Abs(scale.y), Mathf::Abs(scale.z)));
		return Bounds::FromCenterExtents(position, Vector3(radius, radius, radius));
	}

	case PRIMITIVE_TYPE::CAPSULE:
	{
		const float radius = 0.5f * Mathf::Max(Mathf::Abs(scale.x), Mathf::Abs(scale.z));
		const float halfHeight = Mathf::Max(Mathf::Abs(scale.y) - radius, 0.0f);
		const Vector3 up = rotation * Vector3::UP;
		Bounds bounds(position - up * halfHeight, position - up * halfHeight);
		bounds.Encapsulate(position + up * halfHeight);
		return bounds.Expanded(radius);
	}
	}
	return Bounds(position, position);
}

void PrimitiveRenderer::CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue)
{
	const Transform* transform = GetTransform();
	const Vector3 position = transform->GetPosition();
	const Quaternion rotation = transform->GetRotation();
	const Vector3 scale = transform->GetLossyScale();
	const Vector3 sortPosition = worldBounds.GetCenter();

	switch (type_)
	{
	case PRIMITIVE_TYPE::CUBE:
		UpdateChecker(scale);
		queue.Add(PrimitiveMesh::GetCube(), 0, material_, Graphics::MakeMatrix(position, rotation, scale), sortPosition);
		break;

	case PRIMITIVE_TYPE::SPHERE:
	{
		// 球はいちばん大きい軸に合わせる（つぶれた球にはしない）
		const float diameter = Mathf::Max(Mathf::Abs(scale.x), Mathf::Max(Mathf::Abs(scale.y), Mathf::Abs(scale.z)));
		UpdateChecker(Vector3::ZERO);
		queue.Add(PrimitiveMesh::GetSphere(), 0, material_, Graphics::MakeMatrix(position, rotation, Vector3(diameter, diameter, diameter)), sortPosition);
		break;
	}

	case PRIMITIVE_TYPE::CAPSULE:
	{
		// 半径は横（X・Z）の大きい方、高さは Y で決める（CapsuleCollider と同じ）
		const float radius = 0.5f * Mathf::Max(Mathf::Abs(scale.x), Mathf::Abs(scale.z));
		const float halfHeight = Mathf::Max(Mathf::Abs(scale.y) - radius, 0.0f);
		UpdateChecker(Vector3::ZERO);
		queue.Add(GetCapsuleMesh(radius, halfHeight), 0, material_, Graphics::MakeMatrix(position, rotation, Vector3::ONE), sortPosition);
		break;
	}
	}
}

void PrimitiveRenderer::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	const char* typeNames[] = { "Cube", "Sphere", "Capsule" };
	int typeIndex = static_cast<int>(type_);
	if (ImGui::Combo("形", &typeIndex, typeNames, IM_ARRAYSIZE(typeNames)))
	{
		type_ = static_cast<PRIMITIVE_TYPE>(typeIndex);
	}
	if (ImGui::ColorEdit4("色", &color_.r))
	{
		SetColor(color_);
	}
	ImGui::Checkbox("市松模様（上面）", &isCheckered_);
	if (isCheckered_)
	{
		ImGui::ColorEdit3("2 色目", &checkerColor_.r);
		ImGui::DragFloat("マスの大きさ", &checkerTileSize_, 0.05f, 0.1f, 100.0f);
	}
	material_.DrawInspector("マテリアル");
#endif
}

PRIMITIVE_TYPE PrimitiveRenderer::GetPrimitiveType() const
{
	return type_;
}

void PrimitiveRenderer::SetPrimitiveType(PRIMITIVE_TYPE type)
{
	type_ = type;
}

Color PrimitiveRenderer::GetColor() const
{
	return color_;
}

void PrimitiveRenderer::SetColor(const Color& color)
{
	color_ = color;
	material_.SetColor(Material::BASE_COLOR, color_);

	// 半透明なら、混ぜて描き、Z バッファに書かず、不透明なものを描いた後に描く
	material_.SetTransparent(color_.a < 1.0f);
}

void PrimitiveRenderer::SetChecker(const Color& secondColor, float tileSize)
{
	isCheckered_ = true;
	checkerColor_ = secondColor;
	checkerTileSize_ = tileSize;
}

Material& PrimitiveRenderer::GetMaterial()
{
	return material_;
}

const Material& PrimitiveRenderer::GetMaterial() const
{
	return material_;
}

void PrimitiveRenderer::UpdateChecker(const Vector3& scale)
{
	if (!isCheckered_ || checkerTileSize_ <= 0.0f || scale.x == 0.0f || scale.z == 0.0f)
	{
		material_.SetVector(CHECKER_TILES, 0.0f, 0.0f);
		return;
	}
	// 上面にちょうど収まるマス数にする（端が半端なマスにならない）
	const float maxTiles = static_cast<float>(MAX_CHECKER_TILES);
	const float tilesX = Mathf::Clamp(std::round(Mathf::Abs(scale.x) / checkerTileSize_), 1.0f, maxTiles);
	const float tilesZ = Mathf::Clamp(std::round(Mathf::Abs(scale.z) / checkerTileSize_), 1.0f, maxTiles);
	material_.SetVector(CHECKER_TILES, tilesX, tilesZ);
	material_.SetColor(CHECKER_COLOR, checkerColor_);
}

const Mesh& PrimitiveRenderer::GetCapsuleMesh(float radius, float halfHeight)
{
	const bool isChanged = Mathf::Abs(radius - capsuleRadius_) > CAPSULE_SIZE_EPSILON
		|| Mathf::Abs(halfHeight - capsuleHalfHeight_) > CAPSULE_SIZE_EPSILON;
	if (capsuleMesh_ == nullptr || isChanged)
	{
		if (capsuleMesh_ == nullptr)
		{
			capsuleMesh_ = std::make_unique<Mesh>();
		}
		PrimitiveMesh::CreateCapsule(*capsuleMesh_, radius, halfHeight);
		capsuleRadius_ = radius;
		capsuleHalfHeight_ = halfHeight;
	}
	return *capsuleMesh_;
}
