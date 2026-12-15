#include "Engine/Spatial/DynamicAabbTree.h"

#include <algorithm>

DynamicAabbTree::DynamicAabbTree(float margin)
	: margin_(margin)
{
}

int DynamicAabbTree::CreateProxy(const Bounds& bounds, void* userData)
{
	const int proxyId = AllocateNode();
	Node& node = nodes_[proxyId];
	node.bounds = bounds.Expanded(margin_);
	node.userData = userData;
	node.height = 0;
	InsertLeaf(proxyId);
	++proxyCount_;
	return proxyId;
}

void DynamicAabbTree::DestroyProxy(int proxyId)
{
	if (proxyId < 0 || proxyId >= static_cast<int>(nodes_.size()) || !IsLeaf(nodes_[proxyId]) || nodes_[proxyId].height < 0)
	{
		return;
	}
	RemoveLeaf(proxyId);
	FreeNode(proxyId);
	--proxyCount_;
}

bool DynamicAabbTree::MoveProxy(int proxyId, const Bounds& bounds)
{
	// 太らせた箱の中で動いているうちは、木はそのまま（ほとんどのフレームはここで終わる）
	if (nodes_[proxyId].bounds.Contains(bounds))
	{
		return false;
	}
	RemoveLeaf(proxyId);
	nodes_[proxyId].bounds = bounds.Expanded(margin_);
	InsertLeaf(proxyId);
	return true;
}

void* DynamicAabbTree::GetUserData(int proxyId) const
{
	return nodes_[proxyId].userData;
}

const Bounds& DynamicAabbTree::GetFatBounds(int proxyId) const
{
	return nodes_[proxyId].bounds;
}

void DynamicAabbTree::Clear()
{
	nodes_.clear();
	root_ = NULL_NODE;
	freeList_ = NULL_NODE;
	proxyCount_ = 0;
}

int DynamicAabbTree::GetProxyCount() const
{
	return proxyCount_;
}

int DynamicAabbTree::GetNodeCount() const
{
	// 葉が n 個なら、親は n - 1 個
	return proxyCount_ > 0 ? proxyCount_ * 2 - 1 : 0;
}

int DynamicAabbTree::GetHeight() const
{
	return root_ != NULL_NODE ? nodes_[root_].height : 0;
}

int DynamicAabbTree::AllocateNode()
{
	if (freeList_ == NULL_NODE)
	{
		nodes_.push_back(Node());
		return static_cast<int>(nodes_.size()) - 1;
	}
	const int nodeIndex = freeList_;
	freeList_ = nodes_[nodeIndex].parent;
	nodes_[nodeIndex] = Node();
	return nodeIndex;
}

void DynamicAabbTree::FreeNode(int nodeIndex)
{
	Node& node = nodes_[nodeIndex];
	node.parent = freeList_;
	node.child1 = NULL_NODE;
	node.child2 = NULL_NODE;
	node.userData = nullptr;
	node.height = -1;
	freeList_ = nodeIndex;
}

void DynamicAabbTree::InsertLeaf(int leaf)
{
	if (root_ == NULL_NODE)
	{
		root_ = leaf;
		nodes_[root_].parent = NULL_NODE;
		return;
	}

	// 1. 兄弟にする場所を探す。
	//    木のコスト = 親ノードの表面積の合計（大きい箱ほど、調べるときに入りやすく損をする）。
	//    「ここで兄弟にする」コストと「子に降りる」コストの下限を比べ、降りても得をしなくなったら止まる
	const Bounds leafBounds = nodes_[leaf].bounds;
	int index = root_;
	while (!IsLeaf(nodes_[index]))
	{
		const Node& node = nodes_[index];
		const float area = node.bounds.GetSurfaceArea();
		const float combinedArea = Bounds::Union(node.bounds, leafBounds).GetSurfaceArea();

		// ここで新しい親を作って兄弟にするコスト
		const float cost = 2.0f * combinedArea;

		// 下に降りると、少なくともこのノードの箱が広がる分のコストがかかる
		const float inheritanceCost = 2.0f * (combinedArea - area);

		auto childCost = [&](int child)
		{
			const Node& childNode = nodes_[child];
			const float unionArea = Bounds::Union(leafBounds, childNode.bounds).GetSurfaceArea();
			if (IsLeaf(childNode))
			{
				return unionArea + inheritanceCost;
			}
			return (unionArea - childNode.bounds.GetSurfaceArea()) + inheritanceCost;
		};
		const float cost1 = childCost(node.child1);
		const float cost2 = childCost(node.child2);
		if (cost < cost1 && cost < cost2)
		{
			break;
		}
		index = cost1 < cost2 ? node.child1 : node.child2;
	}

	// 2. 見つけた場所に新しい親を作り、元のノードと葉をその子にする（AllocateNode で配列が伸びるので、参照は持たない）
	const int sibling = index;
	const int oldParent = nodes_[sibling].parent;
	const int newParent = AllocateNode();
	nodes_[newParent].parent = oldParent;
	nodes_[newParent].bounds = Bounds::Union(leafBounds, nodes_[sibling].bounds);
	nodes_[newParent].height = nodes_[sibling].height + 1;
	nodes_[newParent].child1 = sibling;
	nodes_[newParent].child2 = leaf;
	nodes_[sibling].parent = newParent;
	nodes_[leaf].parent = newParent;
	if (oldParent == NULL_NODE)
	{
		root_ = newParent;
	}
	else if (nodes_[oldParent].child1 == sibling)
	{
		nodes_[oldParent].child1 = newParent;
	}
	else
	{
		nodes_[oldParent].child2 = newParent;
	}

	// 3. 根まで箱と高さを直す
	Refit(nodes_[leaf].parent);
}

void DynamicAabbTree::RemoveLeaf(int leaf)
{
	if (leaf == root_)
	{
		root_ = NULL_NODE;
		return;
	}

	// 親を消して、兄弟を親の位置に繰り上げる
	const int parent = nodes_[leaf].parent;
	const int grandParent = nodes_[parent].parent;
	const int sibling = nodes_[parent].child1 == leaf ? nodes_[parent].child2 : nodes_[parent].child1;
	if (grandParent == NULL_NODE)
	{
		root_ = sibling;
		nodes_[sibling].parent = NULL_NODE;
		FreeNode(parent);
		return;
	}
	if (nodes_[grandParent].child1 == parent)
	{
		nodes_[grandParent].child1 = sibling;
	}
	else
	{
		nodes_[grandParent].child2 = sibling;
	}
	nodes_[sibling].parent = grandParent;
	FreeNode(parent);
	Refit(grandParent);
}

void DynamicAabbTree::Refit(int nodeIndex)
{
	int index = nodeIndex;
	while (index != NULL_NODE)
	{
		index = Balance(index);
		Node& node = nodes_[index];
		const Node& child1 = nodes_[node.child1];
		const Node& child2 = nodes_[node.child2];
		node.height = 1 + (std::max)(child1.height, child2.height);
		node.bounds = Bounds::Union(child1.bounds, child2.bounds);
		index = node.parent;
	}
}

int DynamicAabbTree::Balance(int nodeIndex)
{
	// 「A の子 B・C、C の子 F・G」で C のほうが 2 以上高いとき、
	// C を A の位置に上げて「C の子 A・F、A の子 B・G」にする（F と G は高いほうを C の下に残す）。
	// つまり、高いほうの子を持ち上げて、左右の高さの差を 1 以内に戻す（AVL 木の回転）
	const int iA = nodeIndex;
	Node& a = nodes_[iA];
	if (IsLeaf(a) || a.height < 2)
	{
		return iA;
	}
	const int iB = a.child1;
	const int iC = a.child2;
	Node& b = nodes_[iB];
	Node& c = nodes_[iC];
	const int balance = c.height - b.height;

	// 持ち上げる子 up（C か B）を、A の親につなぎ直す
	auto replaceInParent = [this, iA](Node& up, int iUp)
	{
		up.parent = nodes_[iA].parent;
		nodes_[iA].parent = iUp;
		if (up.parent == NULL_NODE)
		{
			root_ = iUp;
		}
		else if (nodes_[up.parent].child1 == iA)
		{
			nodes_[up.parent].child1 = iUp;
		}
		else
		{
			nodes_[up.parent].child2 = iUp;
		}
	};

	if (balance > 1)
	{
		// C を持ち上げる
		const int iF = c.child1;
		const int iG = c.child2;
		Node& f = nodes_[iF];
		Node& g = nodes_[iG];
		c.child1 = iA;
		replaceInParent(c, iC);
		if (f.height > g.height)
		{
			c.child2 = iF;
			a.child2 = iG;
			g.parent = iA;
			a.bounds = Bounds::Union(b.bounds, g.bounds);
			c.bounds = Bounds::Union(a.bounds, f.bounds);
			a.height = 1 + (std::max)(b.height, g.height);
			c.height = 1 + (std::max)(a.height, f.height);
		}
		else
		{
			c.child2 = iG;
			a.child2 = iF;
			f.parent = iA;
			a.bounds = Bounds::Union(b.bounds, f.bounds);
			c.bounds = Bounds::Union(a.bounds, g.bounds);
			a.height = 1 + (std::max)(b.height, f.height);
			c.height = 1 + (std::max)(a.height, g.height);
		}
		return iC;
	}

	if (balance < -1)
	{
		// B を持ち上げる（左右を入れ替えただけで同じ）
		const int iD = b.child1;
		const int iE = b.child2;
		Node& d = nodes_[iD];
		Node& e = nodes_[iE];
		b.child1 = iA;
		replaceInParent(b, iB);
		if (d.height > e.height)
		{
			b.child2 = iD;
			a.child1 = iE;
			e.parent = iA;
			a.bounds = Bounds::Union(c.bounds, e.bounds);
			b.bounds = Bounds::Union(a.bounds, d.bounds);
			a.height = 1 + (std::max)(c.height, e.height);
			b.height = 1 + (std::max)(a.height, d.height);
		}
		else
		{
			b.child2 = iE;
			a.child1 = iD;
			d.parent = iA;
			a.bounds = Bounds::Union(c.bounds, d.bounds);
			b.bounds = Bounds::Union(a.bounds, e.bounds);
			a.height = 1 + (std::max)(c.height, d.height);
			b.height = 1 + (std::max)(a.height, e.height);
		}
		return iB;
	}
	return iA;
}

bool DynamicAabbTree::IsLeaf(const Node& node)
{
	return node.child1 == NULL_NODE;
}
