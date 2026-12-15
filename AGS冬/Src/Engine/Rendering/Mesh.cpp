#include "Engine/Rendering/Mesh.h"

#include <utility>
#include <DxLib.h>
#include "Engine/Math/Mathf.h"

namespace
{
	/// <summary>
	/// 色を DxLib の頂点色にする
	/// </summary>
	/// <param name="color">色</param>
	/// <returns>DxLib の頂点色</returns>
	COLOR_U8 ToColorU8(const Color& color)
	{
		return GetColorU8(
			static_cast<int>(Mathf::Clamp01(color.r) * 255.0f + 0.5f),
			static_cast<int>(Mathf::Clamp01(color.g) * 255.0f + 0.5f),
			static_cast<int>(Mathf::Clamp01(color.b) * 255.0f + 0.5f),
			static_cast<int>(Mathf::Clamp01(color.a) * 255.0f + 0.5f));
	}
}

Mesh::Mesh()
{
}

Mesh::~Mesh()
{
	ReleaseBuffers();
}

void Mesh::SetVertices(std::vector<MeshVertex> vertices)
{
	// 数が同じなら頂点バッファの中身だけ書き換える（アニメーションで毎フレーム変えるとき用）
	const bool isSameCount = vertices.size() == vertices_.size();
	vertices_ = std::move(vertices);
	bounds_ = Bounds();
	for (const MeshVertex& vertex : vertices_)
	{
		bounds_.Encapsulate(vertex.position);
	}
	if (isSameCount && !isDirty_ && vertexBuffer_ != -1)
	{
		isVertexDirty_ = true;
	}
	else
	{
		isDirty_ = true;
	}
}

const std::vector<MeshVertex>& Mesh::GetVertices() const
{
	return vertices_;
}

const Bounds& Mesh::GetBounds() const
{
	return bounds_;
}

void Mesh::SetSubMeshCount(int count)
{
	subMeshes_.resize(static_cast<size_t>(count > 0 ? count : 0));
	isDirty_ = true;
}

int Mesh::GetSubMeshCount() const
{
	return static_cast<int>(subMeshes_.size());
}

void Mesh::SetIndices(std::vector<unsigned int> indices, int subMeshIndex)
{
	if (subMeshIndex < 0)
	{
		return;
	}
	if (subMeshIndex >= GetSubMeshCount())
	{
		SetSubMeshCount(subMeshIndex + 1);
	}
	subMeshes_[subMeshIndex] = std::move(indices);
	isDirty_ = true;
}

const std::vector<unsigned int>& Mesh::GetIndices(int subMeshIndex) const
{
	static const std::vector<unsigned int> EMPTY;
	if (subMeshIndex < 0 || subMeshIndex >= GetSubMeshCount())
	{
		return EMPTY;
	}
	return subMeshes_[subMeshIndex];
}

int Mesh::GetTriangleCount() const
{
	size_t count = 0;
	for (const std::vector<unsigned int>& indices : subMeshes_)
	{
		count += indices.size() / 3;
	}
	return static_cast<int>(count);
}

void Mesh::Clear()
{
	vertices_.clear();
	bounds_ = Bounds();
	subMeshes_.clear();
	isDirty_ = true;
}

void Mesh::Draw(int subMeshIndex) const
{
	if (isDirty_)
	{
		Upload();
	}
	else if (isVertexDirty_)
	{
		UploadVertices();
	}
	if (vertexBuffer_ == -1 || subMeshIndex < 0 || subMeshIndex >= static_cast<int>(indexBuffers_.size()))
	{
		return;
	}
	const int indexBuffer = indexBuffers_[subMeshIndex];
	if (indexBuffer == -1)
	{
		return;
	}
	DrawPolygonIndexed3DToShader_UseVertexBuffer(vertexBuffer_, indexBuffer);
}

void Mesh::Upload() const
{
	ReleaseBuffers();
	isDirty_ = false;
	isVertexDirty_ = false;
	if (vertices_.empty())
	{
		return;
	}

	// 頂点を DxLib の形にして送る
	vertexBuffer_ = CreateVertexBuffer(static_cast<int>(vertices_.size()), DX_VERTEX_TYPE_SHADER_3D);
	if (vertexBuffer_ == -1)
	{
		return;
	}
	UploadVertices();

	// サブメッシュごとのインデックスバッファ（三角形の無いものは -1）
	indexBuffers_.assign(subMeshes_.size(), -1);
	for (size_t i = 0; i < subMeshes_.size(); ++i)
	{
		const std::vector<unsigned int>& indices = subMeshes_[i];
		if (indices.size() < 3)
		{
			continue;
		}
		const int indexBuffer = CreateIndexBuffer(static_cast<int>(indices.size()), DX_INDEX_TYPE_32BIT);
		if (indexBuffer == -1)
		{
			continue;
		}
		SetIndexBufferData(0, indices.data(), static_cast<int>(indices.size()), indexBuffer);
		indexBuffers_[i] = indexBuffer;
	}
}

void Mesh::ReleaseBuffers() const
{
	if (vertexBuffer_ != -1)
	{
		DeleteVertexBuffer(vertexBuffer_);
		vertexBuffer_ = -1;
	}
	for (int indexBuffer : indexBuffers_)
	{
		if (indexBuffer != -1)
		{
			DeleteIndexBuffer(indexBuffer);
		}
	}
	indexBuffers_.clear();
}

void Mesh::UploadVertices() const
{
	isVertexDirty_ = false;
	if (vertexBuffer_ == -1)
	{
		return;
	}
	std::vector<VERTEX3DSHADER> vertices(vertices_.size());
	for (size_t i = 0; i < vertices_.size(); ++i)
	{
		const MeshVertex& source = vertices_[i];
		VERTEX3DSHADER& vertex = vertices[i];
		vertex = {};
		vertex.pos = source.position.ToDxVector();
		vertex.norm = source.normal.ToDxVector();
		vertex.dif = ToColorU8(source.color);
		vertex.spc = GetColorU8(0, 0, 0, 0);
		vertex.u = source.uv.x;
		vertex.v = source.uv.y;
		vertex.su = source.uv2.x;
		vertex.sv = source.uv2.y;
	}
	SetVertexBufferData(0, vertices.data(), static_cast<int>(vertices.size()), vertexBuffer_);
}
