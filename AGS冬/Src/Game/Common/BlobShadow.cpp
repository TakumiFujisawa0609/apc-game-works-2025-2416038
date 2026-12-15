#include "Game/Common/BlobShadow.h"

#include <string>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Physics/Physics.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/PrimitiveMesh.h"
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Scene/Transform.h"
#include "Game/Common/GameLayer.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

BlobShadow::BlobShadow(float radius)
	: radius_(radius)
	, material_(SHADER_NAME)
{
	material_.SetTransparent(true);
	material_.SetCullMode(CULL_MODE::OFF);
}

const char* BlobShadow::GetTypeName() const
{
	return "BlobShadow";
}

void BlobShadow::LateUpdate()
{
	// 足元より少し上から真下へ（足元がわずかに地面へめり込んでいても当たるように）
	const Vector3 origin = GetTransform()->GetPosition() + Vector3::UP * 0.2f;
	RaycastHit hit;
	isHit_ = Physics::Raycast(origin, Vector3::DOWN, hit, maxDistance_, GameLayer::GetEnvironmentMask());
	if (isHit_)
	{
		hitPoint_ = hit.point;
		hitNormal_ = hit.normal;
		hitDistance_ = hit.distance;
	}
}

Bounds BlobShadow::GetBounds() const
{
	if (!isHit_)
	{
		return Bounds();
	}
	// 影の円は地面の上の点を中心に、最大の半径まで広がる
	return Bounds::FromCenterExtents(hitPoint_, Vector3(radius_, radius_, radius_));
}

void BlobShadow::CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue)
{
	if (!isHit_)
	{
		return;
	}

	// 高いところにいるほど薄く小さくする
	const float heightRate = Mathf::Clamp01(hitDistance_ / maxDistance_);
	const float alpha = maxAlpha_ * (1.0f - heightRate);
	const float radius = radius_ * (1.0f - heightRate * 0.5f);

	// 板（XY 平面）の X・Y 軸を面に沿わせ、Z 軸を面の法線に向ける。円はシェーダーで切り抜く
	const Quaternion rotation = Quaternion::LookRotation(Vector3::Cross(Vector3::RIGHT, hitNormal_), hitNormal_);
	const Vector3 center = hitPoint_ + hitNormal_ * SURFACE_OFFSET;
	const float diameter = radius * 2.0f;
	const MATRIX matrix = Graphics::MakeMatrix(
		rotation * Vector3::RIGHT * diameter,
		rotation * Vector3::FORWARD * diameter,
		hitNormal_,
		center);

	material_.SetColor(Material::BASE_COLOR, Color(0.0f, 0.0f, 0.0f, alpha));
	material_.SetFloat(SOFTNESS, softness_);
	queue.Add(PrimitiveMesh::GetQuad(), 0, material_, matrix, center);
}

void BlobShadow::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::DragFloat("半径", &radius_, 0.01f, 0.0f, 5.0f);
	ImGui::DragFloat("最大距離", &maxDistance_, 0.1f, 0.1f, 100.0f);
	ImGui::SliderFloat("濃さ", &maxAlpha_, 0.0f, 1.0f);
	ImGui::SliderFloat("ふちのぼかし", &softness_, 0.0f, 1.0f);
	ImGui::Text("地面までの距離: %s", isHit_ ? std::to_string(hitDistance_ - 0.2f).c_str() : "なし");
	material_.DrawInspector("マテリアル");
#endif
}
