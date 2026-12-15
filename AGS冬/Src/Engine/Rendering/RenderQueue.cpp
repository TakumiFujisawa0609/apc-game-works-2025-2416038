#include "Engine/Rendering/RenderQueue.h"

#include <algorithm>
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Graphics.h"
#include "Engine/Rendering/Material.h"
#include "Engine/Rendering/Shader.h"

namespace
{
	// 各部分のビット数
	constexpr int QUEUE_BITS = 12;
	constexpr int SHADER_BITS = 12;
	constexpr int DEPTH_BITS = 24;
	constexpr int SEQUENCE_BITS = 16;

	/// <summary>
	/// 値をビット数に収まるよう切り詰める
	/// </summary>
	/// <param name="value">値</param>
	/// <param name="bits">ビット数</param>
	/// <returns>切り詰めた値</returns>
	uint64_t Mask(uint64_t value, int bits)
	{
		return value & ((uint64_t(1) << bits) - 1);
	}
}

RenderQueue::RenderQueue()
{
}

void RenderQueue::Begin(const RenderView& view)
{
	view_ = view;
	commands_.clear();
	transparentCount_ = 0;
}

void RenderQueue::Add(const Mesh& mesh, int subMeshIndex, const Material& material, const MATRIX& objectToWorld, const Vector3& sortPosition)
{
	// 奥行きはカメラの前方向に沿った距離（真横の物も正しく並ぶ）。Far で 0〜1 にする
	const float depth = Vector3::Dot(sortPosition - view_.position, view_.forward);
	const float depth01 = Mathf::Clamp01(depth / Mathf::Max(view_.farClip, 0.001f));

	DrawCommand command;
	command.mesh = &mesh;
	command.subMeshIndex = subMeshIndex;
	command.material = &material;
	command.objectToWorld = objectToWorld;
	const int renderQueue = material.GetRenderState().renderQueue;
	command.sortKey = MakeSortKey(renderQueue, material.GetActiveShader()->GetId(), depth01, static_cast<int>(commands_.size()));
	commands_.push_back(command);
	if (renderQueue >= BACK_TO_FRONT_QUEUE)
	{
		++transparentCount_;
	}
}

void RenderQueue::Sort()
{
	std::sort(commands_.begin(), commands_.end(), [](const DrawCommand& a, const DrawCommand& b)
	{
		return a.sortKey < b.sortKey;
	});
}

void RenderQueue::Execute() const
{
	for (const DrawCommand& command : commands_)
	{
		Graphics::DrawMesh(*command.mesh, command.subMeshIndex, *command.material, command.objectToWorld);
	}
}

const std::vector<DrawCommand>& RenderQueue::GetCommands() const
{
	return commands_;
}

int RenderQueue::GetTransparentCount() const
{
	return transparentCount_;
}

uint64_t RenderQueue::MakeSortKey(int renderQueue, int shaderId, float depth01, int sequence)
{
	const uint64_t queue = Mask(static_cast<uint64_t>((std::max)(renderQueue, 0)), QUEUE_BITS);
	const uint64_t shader = Mask(static_cast<uint64_t>((std::max)(shaderId, 0)), SHADER_BITS);
	const uint64_t maxDepth = (uint64_t(1) << DEPTH_BITS) - 1;
	const uint64_t nearToFar = static_cast<uint64_t>(Mathf::Clamp01(depth01) * static_cast<float>(maxDepth));
	const uint64_t order = Mask(static_cast<uint64_t>(sequence), SEQUENCE_BITS);

	uint64_t key = queue << (64 - QUEUE_BITS);
	if (renderQueue >= BACK_TO_FRONT_QUEUE)
	{
		// 半透明：奥ほど小さい鍵にして先に描く
		const uint64_t farToNear = maxDepth - nearToFar;
		key |= farToNear << (SHADER_BITS + SEQUENCE_BITS);
		key |= shader << SEQUENCE_BITS;
	}
	else
	{
		// 不透明：シェーダーでまとめ、その中で手前から
		key |= shader << (DEPTH_BITS + SEQUENCE_BITS);
		key |= nearToFar << SEQUENCE_BITS;
	}
	return key | order;
}
