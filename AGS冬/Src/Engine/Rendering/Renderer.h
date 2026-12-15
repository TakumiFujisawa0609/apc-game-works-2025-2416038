#pragma once

#include "Engine/Math/Bounds.h"
#include "Engine/Scene/Component.h"

class RenderQueue;
class RenderWorld;
struct RenderView;

// 描画するコンポーネントの基底クラス（Unity の Renderer 相当）
// 有効な間だけ、所属するシーンの RenderWorld に登録される。
// Renderer は自分で描かず、次の 2 つに答えるだけにする：
//   ・GetBounds           ：ワールドでどこにあるか（カリングと並べ替えに使う）
//   ・CollectDrawCommands ：映るとき、何をどのマテリアルで描くか（RenderQueue に積む）
// 描くかどうか（カリング）と描く順番（並べ替え）は RenderWorld / RenderQueue が決める。
class Renderer : public Component
{
public:
	Renderer();
	~Renderer() override;

	void OnEnable() override;
	void OnDisable() override;

	/// <summary>
	/// ワールドでの箱を求める（カリングに使う。描く物が全部入っていればよい）
	/// </summary>
	/// <returns>ワールドでの箱</returns>
	virtual Bounds GetBounds() const = 0;

	/// <summary>
	/// 描画命令を積む（カリングで映ると分かったものだけ呼ばれる）
	/// </summary>
	/// <param name="view">カメラの情報</param>
	/// <param name="worldBounds">このフレームの箱（GetBounds の結果。並べ替えの位置に使う）</param>
	/// <param name="queue">積む先</param>
	virtual void CollectDrawCommands(const RenderView& view, const Bounds& worldBounds, RenderQueue& queue) = 0;

protected:
	/// <summary>
	/// 所属するシーンの描画の世界
	/// </summary>
	/// <returns>描画の世界（シーンが無ければ nullptr）</returns>
	RenderWorld* GetWorld() const;

private:
	// BVH での番号と、このフレームの箱は RenderWorld だけが書き換える
	friend class RenderWorld;

	int proxyId_ = -1;
	Bounds worldBounds_;
};
