#include "Engine/Rendering/RenderWorld.h"

#include <algorithm>
#include "Engine/Rendering/Renderer.h"
#include "Engine/Scene/Transform.h"

namespace
{
	/// <summary>
	/// Renderer の箱を求める（まだ描く物が無くて箱が空なら、位置だけの箱にする。空の箱を木に入れると壊れるため）
	/// </summary>
	/// <param name="renderer">Renderer</param>
	/// <returns>ワールドでの箱</returns>
	Bounds ComputeSafeBounds(const Renderer* renderer)
	{
		const Bounds bounds = renderer->GetBounds();
		if (bounds.IsValid())
		{
			return bounds;
		}
		const Vector3 position = renderer->GetTransform()->GetPosition();
		return Bounds(position, position);
	}
}

RenderWorld::RenderWorld()
	: tree_(PROXY_MARGIN)
{
}

RenderWorld::~RenderWorld()
{
}

void RenderWorld::AddRenderer(Renderer* renderer)
{
	if (std::find(renderers_.begin(), renderers_.end(), renderer) != renderers_.end())
	{
		return;
	}
	renderers_.push_back(renderer);
	renderer->proxyId_ = tree_.CreateProxy(ComputeSafeBounds(renderer), renderer);
}

void RenderWorld::RemoveRenderer(Renderer* renderer)
{
	const auto it = std::find(renderers_.begin(), renderers_.end(), renderer);
	if (it == renderers_.end())
	{
		return;
	}
	tree_.DestroyProxy(renderer->proxyId_);
	renderer->proxyId_ = DynamicAabbTree::NULL_NODE;
	renderers_.erase(it);
	visible_.erase(std::remove(visible_.begin(), visible_.end(), renderer), visible_.end());
}

void RenderWorld::Render(const RenderView& view)
{
	// 1. 同期
	SyncBounds();

	// 2. カリング（止めているときは、止めたときの視錐台を使い続ける）
	if (!isCullingFrozen_ || !hasCullingFrustum_)
	{
		cullingFrustum_ = view.frustum;
		hasCullingFrustum_ = true;
	}
	Cull(cullingFrustum_);

	// 3. 収集
	queue_.Begin(view);
	for (Renderer* renderer : visible_)
	{
		renderer->CollectDrawCommands(view, renderer->worldBounds_, queue_);
	}

	// 4. 並べ替え → 5. 実行
	queue_.Sort();
	queue_.Execute();

	stats_.rendererCount = static_cast<int>(renderers_.size());
	stats_.visibleCount = static_cast<int>(visible_.size());
	stats_.commandCount = static_cast<int>(queue_.GetCommands().size());
	stats_.transparentCount = queue_.GetTransparentCount();
}

void RenderWorld::SetCullingEnabled(bool isEnabled)
{
	isCullingEnabled_ = isEnabled;
}

bool RenderWorld::IsCullingEnabled() const
{
	return isCullingEnabled_;
}

void RenderWorld::SetCullingFrozen(bool isFrozen)
{
	isCullingFrozen_ = isFrozen;
}

bool RenderWorld::IsCullingFrozen() const
{
	return isCullingFrozen_;
}

const Frustum& RenderWorld::GetCullingFrustum() const
{
	return cullingFrustum_;
}

const std::vector<Renderer*>& RenderWorld::GetRenderers() const
{
	return renderers_;
}

const std::vector<Renderer*>& RenderWorld::GetVisibleRenderers() const
{
	return visible_;
}

const DynamicAabbTree& RenderWorld::GetTree() const
{
	return tree_;
}

const RenderStats& RenderWorld::GetStats() const
{
	return stats_;
}

void RenderWorld::SyncBounds()
{
	// Transform は変わったかどうかを覚えていないので、全部の箱を計算し直す（太らせた箱の中なら木は変わらない）
	for (Renderer* renderer : renderers_)
	{
		renderer->worldBounds_ = ComputeSafeBounds(renderer);
		tree_.MoveProxy(renderer->proxyId_, renderer->worldBounds_);
	}
}

void RenderWorld::Cull(const Frustum& frustum)
{
	visible_.clear();
	if (!isCullingEnabled_)
	{
		visible_ = renderers_;
		return;
	}
	// BVH をたどる：親の箱が外なら、その下の物はまとめて捨てる。親が完全に中なら、その下は調べずに全部残す。
	// 葉は太らせた箱なので、最後に本当の箱でもう一度調べる
	tree_.Query(frustum, [this, &frustum](int proxyId)
	{
		Renderer* renderer = static_cast<Renderer*>(tree_.GetUserData(proxyId));
		if (frustum.Intersects(renderer->worldBounds_))
		{
			visible_.push_back(renderer);
		}
		return true;
	});
}
