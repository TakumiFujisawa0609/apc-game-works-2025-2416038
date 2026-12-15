#pragma once

#include <vector>
#include "Engine/Rendering/DrawCommand.h"
#include "Engine/Rendering/RenderView.h"

// 描画命令を集めて、並べ替えて、描く（URP の DrawRenderers + SortingSettings 相当）
//
// 並べ替えの鍵（64 ビット。小さいほど先）：
//   不透明  [描画順 12][シェーダー 12][手前からの奥行き 24][積んだ順 16]
//           → 同じシェーダーをまとめ（切り替えが減る）、その中では手前から描く（奥の物が Z テストで捨てられ、塗る量が減る）
//   半透明  [描画順 12][奥からの奥行き 24][シェーダー 12][積んだ順 16]
//           → 奥から描く（手前の半透明が奥の色と正しく混ざる。順番を間違えると奥の物が消えて見える）
// 鍵を 1 つの整数にしておくと、比べる回数の多い並べ替えが整数の比較だけで済む。
class RenderQueue
{
public:
	// 不透明の描画順
	static constexpr int OPAQUE_QUEUE = 2000;

	// 半透明の描画順
	static constexpr int TRANSPARENT_QUEUE = 3000;

	// これ以上の描画順は半透明として奥から描く（Unity と同じ境目）
	static constexpr int BACK_TO_FRONT_QUEUE = 2500;

	RenderQueue();

	/// <summary>
	/// 命令を全部消して、並べ替えに使うカメラを設定する
	/// </summary>
	/// <param name="view">カメラの情報</param>
	void Begin(const RenderView& view);

	/// <summary>
	/// 描画命令を積む
	/// </summary>
	/// <param name="mesh">メッシュ</param>
	/// <param name="subMeshIndex">サブメッシュの番号</param>
	/// <param name="material">マテリアル</param>
	/// <param name="objectToWorld">モデル → ワールドの行列</param>
	/// <param name="sortPosition">並べ替えに使う位置（ふつうは箱の中心）</param>
	void Add(const Mesh& mesh, int subMeshIndex, const Material& material, const MATRIX& objectToWorld, const Vector3& sortPosition);

	/// <summary>
	/// 並べ替える
	/// </summary>
	void Sort();

	/// <summary>
	/// 並んだ順に描く
	/// </summary>
	void Execute() const;

	/// <summary>
	/// 積んだ命令の一覧（並べ替えの確認用）
	/// </summary>
	/// <returns>描画命令の一覧</returns>
	const std::vector<DrawCommand>& GetCommands() const;

	/// <summary>
	/// 半透明として奥から描いた命令の数
	/// </summary>
	/// <returns>半透明の命令の数</returns>
	int GetTransparentCount() const;

	/// <summary>
	/// 並べ替えの鍵を作る
	/// </summary>
	/// <param name="renderQueue">描画順</param>
	/// <param name="shaderId">シェーダーの番号</param>
	/// <param name="depth01">カメラからの奥行き（0〜1）</param>
	/// <param name="sequence">積んだ順</param>
	/// <returns>並べ替えの鍵</returns>
	static uint64_t MakeSortKey(int renderQueue, int shaderId, float depth01, int sequence);

private:
	RenderView view_;
	std::vector<DrawCommand> commands_;
	int transparentCount_ = 0;
};
