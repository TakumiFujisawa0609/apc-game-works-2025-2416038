#pragma once

#include <vector>
#include "Engine/Rendering/RenderQueue.h"
#include "Engine/Spatial/DynamicAabbTree.h"

class Renderer;

// 1 フレームの描画の数（デバッグ表示用）
struct RenderStats
{
	int rendererCount = 0;		// 登録されている Renderer の数
	int visibleCount = 0;		// カリングで残った（映る）Renderer の数
	int commandCount = 0;		// 描画命令の数
	int transparentCount = 0;	// そのうち半透明（奥から描いた）の数
};

// 描画の世界（シーンごとに 1 つ。URP のカリング + 描画パス相当）
// 1 フレームの描画を、次の順に行う：
//   1. 同期     ：Renderer の箱（ワールド）を BVH に反映する
//   2. カリング ：BVH で視錐台に入る Renderer だけを集める
//   3. 収集     ：映る Renderer に描画命令を積んでもらう
//   4. 並べ替え ：不透明は手前から、半透明は奥から
//   5. 実行     ：並んだ順に描く
// Renderer は「何を描くか」だけを答え、「どの順で描くか・描くかどうか」はここで決める。
class RenderWorld
{
public:
	// BVH の箱を太らせる量（物理より大きめ。描画の箱は細かく合っていなくてよい）
	static constexpr float PROXY_MARGIN = 0.25f;

	RenderWorld();
	~RenderWorld();

	RenderWorld(const RenderWorld&) = delete;
	RenderWorld& operator=(const RenderWorld&) = delete;

	/// <summary>
	/// Renderer を登録する（Renderer::OnEnable から呼ばれる）
	/// </summary>
	/// <param name="renderer">Renderer</param>
	void AddRenderer(Renderer* renderer);

	/// <summary>
	/// Renderer の登録を外す（Renderer::OnDisable から呼ばれる）
	/// </summary>
	/// <param name="renderer">Renderer</param>
	void RemoveRenderer(Renderer* renderer);

	/// <summary>
	/// 1 フレーム分を描く（同期 → カリング → 収集 → 並べ替え → 実行）
	/// </summary>
	/// <param name="view">カメラの情報</param>
	void Render(const RenderView& view);

	/// <summary>
	/// カリングするか設定する（切ると全部描く。比べる用）
	/// </summary>
	/// <param name="isEnabled">カリングするか</param>
	void SetCullingEnabled(bool isEnabled);

	/// <summary>
	/// カリングするか
	/// </summary>
	/// <returns>カリングするなら true</returns>
	bool IsCullingEnabled() const;

	/// <summary>
	/// カリングに使う視錐台を今のまま止めるか設定する（止めてカメラを動かすと、外した物が見える）
	/// </summary>
	/// <param name="isFrozen">止めるか</param>
	void SetCullingFrozen(bool isFrozen);

	/// <summary>
	/// カリングに使う視錐台を止めているか
	/// </summary>
	/// <returns>止めていれば true</returns>
	bool IsCullingFrozen() const;

	/// <summary>
	/// 最後のカリングに使った視錐台（デバッグ表示用）
	/// </summary>
	/// <returns>視錐台</returns>
	const Frustum& GetCullingFrustum() const;

	/// <summary>
	/// 登録されている Renderer の一覧
	/// </summary>
	/// <returns>Renderer の一覧</returns>
	const std::vector<Renderer*>& GetRenderers() const;

	/// <summary>
	/// 最後のカリングで残った Renderer の一覧
	/// </summary>
	/// <returns>映る Renderer の一覧</returns>
	const std::vector<Renderer*>& GetVisibleRenderers() const;

	/// <summary>
	/// BVH（デバッグ表示用）
	/// </summary>
	/// <returns>BVH</returns>
	const DynamicAabbTree& GetTree() const;

	/// <summary>
	/// このフレームの描画の数
	/// </summary>
	/// <returns>描画の数</returns>
	const RenderStats& GetStats() const;

private:
	/// <summary>
	/// 全 Renderer の箱を BVH に反映する
	/// </summary>
	void SyncBounds();

	/// <summary>
	/// 視錐台に入る Renderer を集める
	/// </summary>
	/// <param name="frustum">視錐台</param>
	void Cull(const Frustum& frustum);

	DynamicAabbTree tree_;
	std::vector<Renderer*> renderers_;
	std::vector<Renderer*> visible_;
	RenderQueue queue_;
	RenderStats stats_;
	Frustum cullingFrustum_;
	bool isCullingEnabled_ = true;
	bool isCullingFrozen_ = false;
	bool hasCullingFrustum_ = false;
};
