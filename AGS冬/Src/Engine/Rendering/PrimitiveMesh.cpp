#include "Engine/Rendering/PrimitiveMesh.h"

#include <cmath>
#include <vector>
#include "Engine/Math/Mathf.h"

std::unique_ptr<Mesh> PrimitiveMesh::cube_;
std::unique_ptr<Mesh> PrimitiveMesh::sphere_;
std::unique_ptr<Mesh> PrimitiveMesh::quad_;

namespace
{
	// 立方体の 1 面の定義
	struct CubeFace
	{
		Vector3 normal;
		Vector3 axisU;
		Vector3 axisV;
	};

	/// <summary>
	/// 頂点を作る
	/// </summary>
	/// <param name="position">位置</param>
	/// <param name="normal">法線</param>
	/// <param name="uv">テクスチャ座標</param>
	/// <param name="uv2">2 つ目のテクスチャ座標</param>
	/// <returns>頂点</returns>
	MeshVertex MakeVertex(const Vector3& position, const Vector3& normal, const Vector2& uv, const Vector2& uv2 = Vector2(0.0f, 0.0f))
	{
		MeshVertex vertex;
		vertex.position = position;
		vertex.normal = normal;
		vertex.uv = uv;
		vertex.uv2 = uv2;
		return vertex;
	}
}

const Mesh& PrimitiveMesh::GetCube()
{
	if (cube_ == nullptr)
	{
		cube_ = std::make_unique<Mesh>();
		CreateCube(*cube_);
	}
	return *cube_;
}

const Mesh& PrimitiveMesh::GetSphere()
{
	if (sphere_ == nullptr)
	{
		sphere_ = std::make_unique<Mesh>();
		CreateCapsule(*sphere_, 0.5f, 0.0f);
	}
	return *sphere_;
}

const Mesh& PrimitiveMesh::GetQuad()
{
	if (quad_ == nullptr)
	{
		quad_ = std::make_unique<Mesh>();
		CreateQuad(*quad_);
	}
	return *quad_;
}

void PrimitiveMesh::ReleaseAll()
{
	cube_.reset();
	sphere_.reset();
	quad_.reset();
}

void PrimitiveMesh::CreateCube(Mesh& outMesh)
{
	static const CubeFace FACES[] =
	{
		{ Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f) },
		{ Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 1.0f, 0.0f) },
		{ Vector3(0.0f, 1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f) },
		{ Vector3(0.0f, -1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f) },
		{ Vector3(0.0f, 0.0f, 1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f) },
		{ Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f) },
	};

	std::vector<MeshVertex> vertices;
	std::vector<unsigned int> indices;
	for (const CubeFace& face : FACES)
	{
		// 上面だけ印を付ける（市松模様を上面だけに描くため）
		const Vector2 uv2(face.normal.y > 0.5f ? 1.0f : 0.0f, 0.0f);
		const Vector3 center = face.normal * 0.5f;
		const Vector3 u = face.axisU * 0.5f;
		const Vector3 v = face.axisV * 0.5f;
		const unsigned int first = static_cast<unsigned int>(vertices.size());
		vertices.push_back(MakeVertex(center - u - v, face.normal, Vector2(0.0f, 0.0f), uv2));
		vertices.push_back(MakeVertex(center + u - v, face.normal, Vector2(1.0f, 0.0f), uv2));
		vertices.push_back(MakeVertex(center + u + v, face.normal, Vector2(1.0f, 1.0f), uv2));
		vertices.push_back(MakeVertex(center - u + v, face.normal, Vector2(0.0f, 1.0f), uv2));

		// 外から見て時計回りになる向きで三角形を並べる
		const Vector3 cross = Vector3::Cross(u * 2.0f, u * 2.0f + v * 2.0f);
		if (Vector3::Dot(cross, face.normal) > 0.0f)
		{
			indices.insert(indices.end(), { first, first + 1, first + 2, first, first + 2, first + 3 });
		}
		else
		{
			indices.insert(indices.end(), { first, first + 2, first + 1, first, first + 3, first + 2 });
		}
	}
	outMesh.Clear();
	outMesh.SetVertices(std::move(vertices));
	outMesh.SetIndices(std::move(indices), 0);
}

void PrimitiveMesh::CreateCapsule(Mesh& outMesh, float radius, float halfHeight)
{
	// 上の半球（極 → 赤道）と下の半球（赤道 → 極）の輪を順に並べる。赤道の 2 本の間が円柱の側面になる
	const int ringCount = (HEMISPHERE_RINGS + 1) * 2;
	const int columnCount = ROUND_SEGMENTS + 1;
	const Vector3 top(0.0f, halfHeight, 0.0f);
	const Vector3 bottom(0.0f, -halfHeight, 0.0f);

	std::vector<MeshVertex> vertices;
	vertices.reserve(static_cast<size_t>(ringCount * columnCount));
	for (int ring = 0; ring < ringCount; ++ring)
	{
		const bool isTop = ring <= HEMISPHERE_RINGS;
		const int index = isTop ? ring : ring - (HEMISPHERE_RINGS + 1);
		const float latitude = isTop
			? (90.0f - 90.0f * index / HEMISPHERE_RINGS) * Mathf::DEG2RAD
			: (-90.0f * index / HEMISPHERE_RINGS) * Mathf::DEG2RAD;
		for (int segment = 0; segment < columnCount; ++segment)
		{
			const float longitude = 360.0f * segment / ROUND_SEGMENTS * Mathf::DEG2RAD;
			const Vector3 normal(
				std::cos(longitude) * std::cos(latitude),
				std::sin(latitude),
				std::sin(longitude) * std::cos(latitude));
			const Vector3 position = (isTop ? top : bottom) + normal * radius;
			const Vector2 uv(static_cast<float>(segment) / ROUND_SEGMENTS, static_cast<float>(ring) / (ringCount - 1));
			vertices.push_back(MakeVertex(position, normal, uv));
		}
	}

	std::vector<unsigned int> indices;
	indices.reserve(static_cast<size_t>((ringCount - 1) * ROUND_SEGMENTS * 6));
	for (int ring = 0; ring < ringCount - 1; ++ring)
	{
		for (int segment = 0; segment < ROUND_SEGMENTS; ++segment)
		{
			// (輪, 列) → (輪, 列+1) → (輪+1, 列+1) が外から見て時計回り
			const unsigned int i0 = static_cast<unsigned int>(ring * columnCount + segment);
			const unsigned int i1 = i0 + 1;
			const unsigned int i2 = i1 + static_cast<unsigned int>(columnCount);
			const unsigned int i3 = i0 + static_cast<unsigned int>(columnCount);
			indices.insert(indices.end(), { i0, i1, i2, i0, i2, i3 });
		}
	}
	outMesh.Clear();
	outMesh.SetVertices(std::move(vertices));
	outMesh.SetIndices(std::move(indices), 0);
}

void PrimitiveMesh::CreateQuad(Mesh& outMesh)
{
	const Vector3 normal(0.0f, 0.0f, -1.0f);
	std::vector<MeshVertex> vertices =
	{
		MakeVertex(Vector3(-0.5f, 0.5f, 0.0f), normal, Vector2(0.0f, 0.0f)),
		MakeVertex(Vector3(0.5f, 0.5f, 0.0f), normal, Vector2(1.0f, 0.0f)),
		MakeVertex(Vector3(0.5f, -0.5f, 0.0f), normal, Vector2(1.0f, 1.0f)),
		MakeVertex(Vector3(-0.5f, -0.5f, 0.0f), normal, Vector2(0.0f, 1.0f)),
	};
	outMesh.Clear();
	outMesh.SetVertices(std::move(vertices));
	outMesh.SetIndices({ 0, 1, 2, 0, 2, 3 }, 0);
}
