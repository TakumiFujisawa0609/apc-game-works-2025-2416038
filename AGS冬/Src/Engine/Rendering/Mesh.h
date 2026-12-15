#pragma once

#include <vector>
#include "Engine/Math/Bounds.h"
#include "Engine/Rendering/MeshVertex.h"

// 頂点と三角形の集まり（Unity の Mesh 相当）
// 三角形はサブメッシュに分けて持つ（サブメッシュ i はマテリアル i で描く）。
// 中身を変えたら、次に描くときに GPU の頂点バッファ・インデックスバッファを作り直す（頂点の数が同じなら頂点だけ送り直す）。
// 三角形の表は「時計回り」（DxLib と同じ。外から見て時計回りに並べる）。
class Mesh
{
public:
	Mesh();
	~Mesh();

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	/// <summary>
	/// 頂点を設定する
	/// </summary>
	/// <param name="vertices">頂点</param>
	void SetVertices(std::vector<MeshVertex> vertices);

	/// <summary>
	/// 頂点
	/// </summary>
	/// <returns>頂点</returns>
	const std::vector<MeshVertex>& GetVertices() const;

	/// <summary>
	/// 頂点を囲む箱（モデル座標。SetVertices のたびに求め直す）
	/// </summary>
	/// <returns>頂点を囲む箱</returns>
	const Bounds& GetBounds() const;

	/// <summary>
	/// サブメッシュの数を設定する（増やした分は空）
	/// </summary>
	/// <param name="count">数</param>
	void SetSubMeshCount(int count);

	/// <summary>
	/// サブメッシュの数
	/// </summary>
	/// <returns>サブメッシュの数</returns>
	int GetSubMeshCount() const;

	/// <summary>
	/// サブメッシュの三角形を設定する
	/// </summary>
	/// <param name="indices">頂点番号（3 つで 1 つの三角形）</param>
	/// <param name="subMeshIndex">サブメッシュの番号（数より大きければ数を増やす）</param>
	void SetIndices(std::vector<unsigned int> indices, int subMeshIndex = 0);

	/// <summary>
	/// サブメッシュの頂点番号
	/// </summary>
	/// <param name="subMeshIndex">サブメッシュの番号</param>
	/// <returns>サブメッシュの頂点番号</returns>
	const std::vector<unsigned int>& GetIndices(int subMeshIndex) const;

	/// <summary>
	/// 全部の三角形の数
	/// </summary>
	/// <returns>全部の三角形の数</returns>
	int GetTriangleCount() const;

	/// <summary>
	/// 中身を空にする
	/// </summary>
	void Clear();

	/// <summary>
	/// サブメッシュを描く（シェーダー・定数・描き方は呼ぶ側で設定しておく。Graphics::DrawMesh から呼ぶ）
	/// </summary>
	/// <param name="subMeshIndex">サブメッシュの番号</param>
	void Draw(int subMeshIndex) const;

private:
	/// <summary>
	/// GPU のバッファを作り直す
	/// </summary>
	void Upload() const;

	/// <summary>
	/// 頂点バッファの中身だけ送り直す
	/// </summary>
	void UploadVertices() const;

	/// <summary>
	/// GPU のバッファを消す
	/// </summary>
	void ReleaseBuffers() const;

	std::vector<MeshVertex> vertices_;
	Bounds bounds_;
	std::vector<std::vector<unsigned int>> subMeshes_;

	mutable int vertexBuffer_ = -1;
	mutable std::vector<int> indexBuffers_;
	mutable bool isDirty_ = true;
	mutable bool isVertexDirty_ = false;
};
