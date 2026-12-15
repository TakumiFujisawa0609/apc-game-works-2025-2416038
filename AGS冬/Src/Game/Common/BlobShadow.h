#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Renderer.h"

// 足元に丸い影を落とす（空中でも着地位置が分かるように）
// LateUpdate で真下にレイを飛ばし、当たった面に板を置いて、BlobShadow シェーダーでふちのぼけた円を描く。
class BlobShadow : public Renderer
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="radius">影の半径</param>
	explicit BlobShadow(float radius = 0.45f);

	const char* GetTypeName() const override;
	void LateUpdate() override;
	Bounds GetBounds() const override;
	void CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue) override;
	void OnInspectorGUI() override;

private:
	// 影のシェーダー（Src/Game/Shader/BlobShadowPS.hlsl）
	static constexpr const char* SHADER_NAME = "BlobShadow";

	// ふちのぼかしの幅の名前（BlobShadow シェーダー）
	static constexpr const char* SOFTNESS = "_Softness";

	// 地面から少し浮かせる距離（ちらつき防止）
	static constexpr float SURFACE_OFFSET = 0.02f;

	float radius_ = 0.45f;
	float maxDistance_ = 30.0f;
	float maxAlpha_ = 0.55f;
	float softness_ = 0.35f;
	Material material_;

	bool isHit_ = false;
	Vector3 hitPoint_;
	Vector3 hitNormal_;
	float hitDistance_ = 0.0f;
};
