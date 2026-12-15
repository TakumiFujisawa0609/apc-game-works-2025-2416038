#include "Engine/Rendering/Model.h"

#include <DxLib.h>
#include "Engine/Core/TextEncoding.h"

Model::Model()
{
}

Model::~Model()
{
	if (handle_ != -1)
	{
		MV1DeleteModel(handle_);
		handle_ = -1;
	}
}

bool Model::Load(const std::string& path)
{
	return BeginLoad(path) && FinishLoad();
}

bool Model::BeginLoad(const std::string& path)
{
	path_ = path;
	handle_ = MV1LoadModel(TextEncoding::Utf8ToWide(path).c_str());
	return handle_ != -1;
}

bool Model::FinishLoad()
{
	if (handle_ == -1)
	{
		return false;
	}

	// マテリアル（色とテクスチャ）
	const int materialCount = MV1GetMaterialNum(handle_);
	materialColors_.resize(static_cast<size_t>(materialCount));
	materialTextures_.assign(static_cast<size_t>(materialCount), -1);
	for (int i = 0; i < materialCount; ++i)
	{
		const COLOR_F diffuse = MV1GetMaterialDifColor(handle_, i);
		materialColors_[i] = Color(diffuse.r, diffuse.g, diffuse.b, diffuse.a);
		const int textureIndex = MV1GetMaterialDifMapTexture(handle_, i);
		if (textureIndex >= 0)
		{
			materialTextures_[i] = MV1GetTextureGraphHandle(handle_, textureIndex);
		}
	}

	// アニメーションの名前
	const int animationCount = MV1GetAnimNum(handle_);
	animationNames_.clear();
	for (int i = 0; i < animationCount; ++i)
	{
		const TCHAR* name = MV1GetAnimName(handle_, i);
		animationNames_.push_back(name != nullptr ? TextEncoding::WideToUtf8(name) : "Animation " + std::to_string(i));
	}

	// 参照用メッシュ（読み込んだときの姿勢で、フレームの変換を反映した座標）から頂点と三角形を取り出す
	MV1SetupReferenceMesh(handle_, -1, TRUE);
	const MV1_REF_POLYGONLIST reference = MV1GetReferenceMesh(handle_, -1, TRUE);

	std::vector<MeshVertex> vertices(static_cast<size_t>(reference.VertexNum));
	for (int i = 0; i < reference.VertexNum; ++i)
	{
		const MV1_REF_VERTEX& source = reference.Vertexs[i];
		MeshVertex& vertex = vertices[i];
		vertex.position = Vector3(source.Position.x, source.Position.y, source.Position.z);
		vertex.normal = Vector3(source.Normal.x, source.Normal.y, source.Normal.z);
		vertex.uv = Vector2(source.TexCoord[0].u, source.TexCoord[0].v);
		vertex.uv2 = Vector2(source.TexCoord[1].u, source.TexCoord[1].v);
		// 色はマテリアルで付けるので、頂点色は白にする
		vertex.color = Color(1.0f, 1.0f, 1.0f, 1.0f);
	}

	std::vector<std::vector<unsigned int>> subMeshes(static_cast<size_t>(materialCount > 0 ? materialCount : 1));
	for (int i = 0; i < reference.PolygonNum; ++i)
	{
		const MV1_REF_POLYGON& polygon = reference.Polygons[i];
		const size_t subMesh = polygon.MaterialIndex < subMeshes.size() ? polygon.MaterialIndex : 0;
		for (int corner = 0; corner < 3; ++corner)
		{
			subMeshes[subMesh].push_back(static_cast<unsigned int>(polygon.VIndex[corner]));
		}
	}
	MV1TerminateReferenceMesh(handle_, -1, TRUE);

	mesh_.SetVertices(std::move(vertices));
	mesh_.SetSubMeshCount(static_cast<int>(subMeshes.size()));
	for (size_t i = 0; i < subMeshes.size(); ++i)
	{
		mesh_.SetIndices(std::move(subMeshes[i]), static_cast<int>(i));
	}
	return true;
}

const std::string& Model::GetPath() const
{
	return path_;
}

const Mesh& Model::GetMesh() const
{
	return mesh_;
}

int Model::GetMaterialCount() const
{
	return static_cast<int>(materialColors_.size());
}

Color Model::GetMaterialColor(int index) const
{
	if (index < 0 || index >= GetMaterialCount())
	{
		return Color(1.0f, 1.0f, 1.0f, 1.0f);
	}
	return materialColors_[index];
}

int Model::GetMaterialTexture(int index) const
{
	if (index < 0 || index >= GetMaterialCount())
	{
		return -1;
	}
	return materialTextures_[index];
}

int Model::GetHandle() const
{
	return handle_;
}

int Model::GetAnimationCount() const
{
	return static_cast<int>(animationNames_.size());
}

const std::string& Model::GetAnimationName(int index) const
{
	static const std::string EMPTY;
	if (index < 0 || index >= GetAnimationCount())
	{
		return EMPTY;
	}
	return animationNames_[index];
}

int Model::FindAnimation(const std::string& name) const
{
	for (int i = 0; i < GetAnimationCount(); ++i)
	{
		if (animationNames_[i] == name)
		{
			return i;
		}
	}
	return -1;
}

std::string Model::GetMaterialName(int index) const
{
	if (index < 0 || index >= GetMaterialCount())
	{
		return "";
	}
	const wchar_t* name = MV1GetMaterialName(GetHandle(), index);
	return name != nullptr ? TextEncoding::WideToUtf8(name) : "";
}
