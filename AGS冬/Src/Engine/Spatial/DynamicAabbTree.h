#pragma once

#include <array>
#include <vector>
#include "Engine/Math/Bounds.h"
#include "Engine/Math/Frustum.h"

// 動的 AABB ツリー（BVH：Bounding Volume Hierarchy）
// 物を「箱の入れ子」にして持ち、「この箱と重なる物」「このレイが通る物」「カメラに映る物」を
// 全部の物を調べずに探せるようにする。物理の広域判定（ブロードフェーズ）とカリングの両方で使う。
//
// Box2D の b2DynamicTree と同じ作り：
// ・葉 1 つが物 1 つ（プロキシ）。親は子 2 つを囲む箱
// ・葉の箱は少し太らせて（fat AABB）持つ。少し動いただけなら木を組み直さない
// ・入れるときは「表面積が一番増えない場所」を選び（SAH）、回転で高さの差を 1 以内に保つ（AVL 木と同じ）
class DynamicAabbTree
{
public:
	// 「ノードが無い」を表す番号
	static constexpr int NULL_NODE = -1;

	// 葉の箱を太らせる既定の量
	static constexpr float DEFAULT_MARGIN = 0.1f;

	// 調べるときに使うスタックの大きさ（バランスを保つので、高さは物の数の log2 の 1.44 倍程度にしかならない）
	static constexpr int STACK_CAPACITY = 256;

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="margin">葉の箱を太らせる量</param>
	explicit DynamicAabbTree(float margin = DEFAULT_MARGIN);

	/// <summary>
	/// 物を入れる
	/// </summary>
	/// <param name="bounds">物の箱</param>
	/// <param name="userData">物（Collider* など。探したときにこれを返す）</param>
	/// <returns>プロキシの番号（動かす・消すときに使う）</returns>
	int CreateProxy(const Bounds& bounds, void* userData);

	/// <summary>
	/// 物を取り除く
	/// </summary>
	/// <param name="proxyId">プロキシの番号</param>
	void DestroyProxy(int proxyId);

	/// <summary>
	/// 物の箱を更新する（太らせた箱からはみ出したときだけ入れ直す）
	/// </summary>
	/// <param name="proxyId">プロキシの番号</param>
	/// <param name="bounds">今の箱</param>
	/// <returns>入れ直したら true</returns>
	bool MoveProxy(int proxyId, const Bounds& bounds);

	/// <summary>
	/// プロキシに入れた物を返す
	/// </summary>
	/// <param name="proxyId">プロキシの番号</param>
	/// <returns>CreateProxy で渡した userData</returns>
	void* GetUserData(int proxyId) const;

	/// <summary>
	/// プロキシの太らせた箱を返す
	/// </summary>
	/// <param name="proxyId">プロキシの番号</param>
	/// <returns>太らせた箱</returns>
	const Bounds& GetFatBounds(int proxyId) const;

	/// <summary>
	/// 全部取り除く
	/// </summary>
	void Clear();

	/// <summary>
	/// 入っている物の数を返す
	/// </summary>
	/// <returns>入っている物の数</returns>
	int GetProxyCount() const;

	/// <summary>
	/// 使っているノードの数を返す（葉 + 親）
	/// </summary>
	/// <returns>ノードの数</returns>
	int GetNodeCount() const;

	/// <summary>
	/// 木の高さを返す（空なら 0）
	/// </summary>
	/// <returns>木の高さ</returns>
	int GetHeight() const;

	/// <summary>
	/// 箱と重なる物を探す
	/// </summary>
	/// <param name="bounds">箱</param>
	/// <param name="callback">見つけるたびに呼ぶ bool(int proxyId)。false を返すと打ち切る</param>
	template <class Callback>
	void Query(const Bounds& bounds, Callback&& callback) const;

	/// <summary>
	/// 視錐台の中にある物を探す（親が完全に中なら、その下は調べずに全部返す）
	/// </summary>
	/// <param name="frustum">視錐台</param>
	/// <param name="callback">見つけるたびに呼ぶ bool(int proxyId)。false を返すと打ち切る</param>
	template <class Callback>
	void Query(const Frustum& frustum, Callback&& callback) const;

	/// <summary>
	/// レイが箱を通る物を探す（物そのものに当たるかと、一番近い物は呼び出し側で決める）
	/// </summary>
	/// <param name="origin">始点</param>
	/// <param name="direction">向き（長さ 1）</param>
	/// <param name="maxDistance">最大距離</param>
	/// <param name="callback">float(int proxyId, float maxDistance)。新しい最大距離を返す（当たったら縮める。0 で打ち切る）</param>
	template <class Callback>
	void RayCast(const Vector3& origin, const Vector3& direction, float maxDistance, Callback&& callback) const;

	/// <summary>
	/// 全ノードを順に見る（デバッグ表示用）
	/// </summary>
	/// <param name="visitor">void(const Bounds& bounds, int depth, bool isLeaf)</param>
	template <class Visitor>
	void VisitNodes(Visitor&& visitor) const;

private:
	// ノード（葉なら物 1 つ、親なら子 2 つを囲む箱）
	struct Node
	{
		Bounds bounds;				// 箱（葉は太らせた箱）
		void* userData = nullptr;	// 葉に入れた物
		int parent = NULL_NODE;		// 親（空きノードのときは「次の空きノード」）
		int child1 = NULL_NODE;		// 子 1（葉なら NULL_NODE）
		int child2 = NULL_NODE;		// 子 2
		int height = -1;			// 葉は 0、空きは -1
	};

	/// <summary>
	/// ノードを 1 つ確保する（空きがあれば使い回す）
	/// </summary>
	/// <returns>ノードの番号</returns>
	int AllocateNode();

	/// <summary>
	/// ノードを空きに戻す
	/// </summary>
	/// <param name="nodeIndex">ノードの番号</param>
	void FreeNode(int nodeIndex);

	/// <summary>
	/// 葉を木に入れる（表面積が一番増えない場所を探して、そこの兄弟にする）
	/// </summary>
	/// <param name="leaf">葉の番号</param>
	void InsertLeaf(int leaf);

	/// <summary>
	/// 葉を木から外す（兄弟を親の位置に繰り上げる）
	/// </summary>
	/// <param name="leaf">葉の番号</param>
	void RemoveLeaf(int leaf);

	/// <summary>
	/// 左右の高さの差が 2 以上なら回転させて直す
	/// </summary>
	/// <param name="nodeIndex">調べるノード</param>
	/// <returns>回転後にその位置に来たノード</returns>
	int Balance(int nodeIndex);

	/// <summary>
	/// 葉から根まで、箱と高さを直す（途中で回転もする）
	/// </summary>
	/// <param name="nodeIndex">直し始めるノード</param>
	void Refit(int nodeIndex);

	/// <summary>
	/// 葉かどうか
	/// </summary>
	/// <param name="node">ノード</param>
	/// <returns>葉なら true</returns>
	static bool IsLeaf(const Node& node);

	std::vector<Node> nodes_;
	int root_ = NULL_NODE;
	int freeList_ = NULL_NODE;
	int proxyCount_ = 0;
	float margin_ = DEFAULT_MARGIN;
};

template <class Callback>
void DynamicAabbTree::Query(const Bounds& bounds, Callback&& callback) const
{
	std::array<int, STACK_CAPACITY> stack;
	int count = 0;
	if (root_ != NULL_NODE)
	{
		stack[count++] = root_;
	}
	while (count > 0)
	{
		const int nodeIndex = stack[--count];
		const Node& node = nodes_[nodeIndex];
		if (!node.bounds.Intersects(bounds))
		{
			continue;
		}
		if (IsLeaf(node))
		{
			if (!callback(nodeIndex))
			{
				return;
			}
			continue;
		}
		if (count + 2 <= STACK_CAPACITY)
		{
			stack[count++] = node.child1;
			stack[count++] = node.child2;
		}
	}
}

template <class Callback>
void DynamicAabbTree::Query(const Frustum& frustum, Callback&& callback) const
{
	// ノード番号と「親が完全に中だったか」を組にして積む
	struct Entry
	{
		int node;
		bool isInside;
	};
	std::array<Entry, STACK_CAPACITY> stack;
	int count = 0;
	if (root_ != NULL_NODE)
	{
		stack[count++] = { root_, false };
	}
	while (count > 0)
	{
		const Entry entry = stack[--count];
		const Node& node = nodes_[entry.node];
		bool isInside = entry.isInside;
		if (!isInside)
		{
			const FRUSTUM_TEST result = frustum.Test(node.bounds);
			if (result == FRUSTUM_TEST::OUTSIDE)
			{
				continue;
			}
			isInside = result == FRUSTUM_TEST::INSIDE;
		}
		if (IsLeaf(node))
		{
			if (!callback(entry.node))
			{
				return;
			}
			continue;
		}
		if (count + 2 <= STACK_CAPACITY)
		{
			stack[count++] = { node.child1, isInside };
			stack[count++] = { node.child2, isInside };
		}
	}
}

template <class Callback>
void DynamicAabbTree::RayCast(const Vector3& origin, const Vector3& direction, float maxDistance, Callback&& callback) const
{
	std::array<int, STACK_CAPACITY> stack;
	int count = 0;
	if (root_ != NULL_NODE)
	{
		stack[count++] = root_;
	}
	while (count > 0)
	{
		const int nodeIndex = stack[--count];
		const Node& node = nodes_[nodeIndex];
		float distance = 0.0f;
		if (!node.bounds.IntersectRay(origin, direction, maxDistance, distance))
		{
			continue;
		}
		if (IsLeaf(node))
		{
			// 当たった物があれば最大距離を縮め、それより遠い箱は調べない
			const float newMaxDistance = callback(nodeIndex, maxDistance);
			if (newMaxDistance <= 0.0f)
			{
				return;
			}
			maxDistance = newMaxDistance < maxDistance ? newMaxDistance : maxDistance;
			continue;
		}
		if (count + 2 <= STACK_CAPACITY)
		{
			stack[count++] = node.child1;
			stack[count++] = node.child2;
		}
	}
}

template <class Visitor>
void DynamicAabbTree::VisitNodes(Visitor&& visitor) const
{
	struct Entry
	{
		int node;
		int depth;
	};
	std::array<Entry, STACK_CAPACITY> stack;
	int count = 0;
	if (root_ != NULL_NODE)
	{
		stack[count++] = { root_, 0 };
	}
	while (count > 0)
	{
		const Entry entry = stack[--count];
		const Node& node = nodes_[entry.node];
		visitor(node.bounds, entry.depth, IsLeaf(node));
		if (!IsLeaf(node) && count + 2 <= STACK_CAPACITY)
		{
			stack[count++] = { node.child1, entry.depth + 1 };
			stack[count++] = { node.child2, entry.depth + 1 };
		}
	}
}
