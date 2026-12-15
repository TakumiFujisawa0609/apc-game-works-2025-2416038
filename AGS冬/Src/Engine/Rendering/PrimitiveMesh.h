#pragma once

#include <memory>
#include "Engine/Rendering/Mesh.h"

// 決まった形のメッシュを作る（Unity の GameObject.CreatePrimitive で使われるメッシュ相当）
// Get〜 は共有のメッシュを返す（初めて呼んだときに作る）。Create〜 は渡したメッシュに作る。
class PrimitiveMesh
{
public:
	// 球・カプセルの横方向の分割数
	static constexpr int ROUND_SEGMENTS = 24;

	// 半球の縦方向の分割数
	static constexpr int HEMISPHERE_RINGS = 8;

	/// <summary>
	/// 1×1×1 の立方体（中心が原点）。上面（+Y）の頂点だけ uv2.x = 1
	/// </summary>
	/// <returns>1×1×1 の立方体（中心が原点）。上面（+Y）の頂点だけ uv2.x = 1</returns>
	static const Mesh& GetCube();

	/// <summary>
	/// 直径 1 の球（中心が原点）
	/// </summary>
	/// <returns>直径 1 の球（中心が原点）</returns>
	static const Mesh& GetSphere();

	/// <summary>
	/// 1×1 の板（XY 平面、中心が原点、表は -Z 向き。uv は左上が (0, 0)）
	/// </summary>
	/// <returns>1×1 の板（XY 平面、中心が原点、表は -Z 向き。uv は左上が (0, 0)）</returns>
	static const Mesh& GetQuad();

	/// <summary>
	/// 共有のメッシュを消す（Application が終了時に呼ぶ）
	/// </summary>
	static void ReleaseAll();

	/// <summary>
	/// 立方体を作る
	/// </summary>
	/// <param name="outMesh">作る先</param>
	static void CreateCube(Mesh& outMesh);

	/// <summary>
	/// カプセルを作る（Y 軸向き、中心が原点。halfHeight が 0 なら球）
	/// </summary>
	/// <param name="outMesh">作る先</param>
	/// <param name="radius">半径</param>
	/// <param name="halfHeight">中心から上下の半球の中心までの距離</param>
	static void CreateCapsule(Mesh& outMesh, float radius, float halfHeight);

	/// <summary>
	/// 板を作る
	/// </summary>
	/// <param name="outMesh">作る先</param>
	static void CreateQuad(Mesh& outMesh);

private:
	static std::unique_ptr<Mesh> cube_;
	static std::unique_ptr<Mesh> sphere_;
	static std::unique_ptr<Mesh> quad_;
};
