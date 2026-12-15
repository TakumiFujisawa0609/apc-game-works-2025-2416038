#pragma once

#include <memory>
#include <DxLib.h>
#include "Engine/Math/Quaternion.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Rendering/ConstantBuffer.h"
#include "Engine/Rendering/RenderState.h"

class Material;
class Mesh;

// 自作シェーダーで描く命令をまとめたもの（Unity の Graphics 相当）
//
// 3D はすべて DrawMesh、画面全体の加工（ポストエフェクト）は Blit で描く。
// どちらも Material のシェーダー（HLSL）で描き、DxLib 組み込みのシェーダーは使わない。
// （デバッグ表示の線・UI・ImGui は今までどおり DxLib の描画で描く）
class Graphics
{
public:
	// カメラ・ライト・時間を入れる定数バッファのスロット（HLSL の register(b4)）
	static constexpr int FRAME_BUFFER_SLOT = 4;

	// 物体の行列を入れる定数バッファのスロット（HLSL の register(b5)）
	static constexpr int OBJECT_BUFFER_SLOT = 5;

	// マテリアルの値を入れる定数バッファのスロット（HLSL の register(b6)）
	static constexpr int MATERIAL_BUFFER_SLOT = 6;

	/// <summary>
	/// 準備する（Application が DxLib の初期化後に呼ぶ）
	/// </summary>
	/// <returns>成功したら true</returns>
	static bool Initialize();

	/// <summary>
	/// 後片付け
	/// </summary>
	static void Finalize();

	/// <summary>
	/// カメラ・ライト・時間をシェーダーに渡す（Scene::Render が Camera::Apply の後に呼ぶ）
	/// DxLib に設定されたカメラの行列をそのまま使う。
	/// </summary>
	static void SetupFrame();

	/// <summary>
	/// メッシュを描く
	/// </summary>
	/// <param name="mesh">メッシュ</param>
	/// <param name="subMeshIndex">サブメッシュの番号</param>
	/// <param name="material">マテリアル</param>
	/// <param name="objectToWorld">モデルの座標 → ワールドの行列（MakeMatrix で作る）</param>
	static void DrawMesh(const Mesh& mesh, int subMeshIndex, const Material& material, const MATRIX& objectToWorld);

	/// <summary>
	/// 画像をそのまま別の画像に写す
	/// </summary>
	/// <param name="source">元の画像</param>
	/// <param name="destination">写し先（MakeScreen した画像か DX_SCREEN_BACK）</param>
	static void Blit(int source, int destination);

	/// <summary>
	/// 画像をシェーダーで加工して別の画像に描く（画面全体を覆う四角形を描く。Unity の Graphics.Blit 相当）
	/// 元の画像はマテリアルの "_MainTex" に入り、その大きさは HLSL の _MainTex_TexelSize で分かる。
	/// </summary>
	/// <param name="source">元の画像</param>
	/// <param name="destination">描く先（MakeScreen した画像か DX_SCREEN_BACK。source とは別のもの）</param>
	/// <param name="material">マテリアル</param>
	static void Blit(int source, int destination, const Material& material);

	/// <summary>
	/// 真っ白な小さい画像（テクスチャを設定していないときに使う）
	/// </summary>
	/// <returns>真っ白な小さい画像（テクスチャを設定していないときに使う）</returns>
	static int GetWhiteTexture();

	/// <summary>
	/// このフレームで描いた回数（DrawMesh と Blit）
	/// </summary>
	/// <returns>このフレームで描いた回数（DrawMesh と Blit）</returns>
	static int GetDrawCallCount();

	/// <summary>
	/// 行列を作る（各行に「モデルの X / Y / Z 軸がワールドでどこを向くか（長さ = 拡大率）」と位置を入れる）
	/// </summary>
	/// <param name="axisX">モデルの X 軸</param>
	/// <param name="axisY">モデルの Y 軸</param>
	/// <param name="axisZ">モデルの Z 軸</param>
	/// <param name="position">位置</param>
	/// <returns>行列</returns>
	static MATRIX MakeMatrix(const Vector3& axisX, const Vector3& axisY, const Vector3& axisZ, const Vector3& position);

	/// <summary>
	/// 位置・回転・拡大率から行列を作る
	/// </summary>
	/// <param name="position">位置</param>
	/// <param name="rotation">回転</param>
	/// <param name="scale">拡大率</param>
	/// <returns>行列</returns>
	static MATRIX MakeMatrix(const Vector3& position, const Quaternion& rotation, const Vector3& scale);

private:
	/// <summary>
	/// 物体ごとの値を定数バッファに入れる
	/// </summary>
	/// <param name="objectToWorld">行列</param>
	/// <param name="texelSourceGraph">大きさを _MainTex_TexelSize に入れる画像（-1 なら入れない）</param>
	static void SetObject(const MATRIX& objectToWorld, int texelSourceGraph);

	/// <summary>
	/// DxLib に描き方を設定する
	/// </summary>
	/// <param name="state">描き方</param>
	static void ApplyRenderState(const RenderState& state);

	/// <summary>
	/// 描き方とテクスチャを元に戻す（DxLib の描画に影響しないように）
	/// </summary>
	/// <param name="textureSlotEnd">セットしたテクスチャの最大の番号 + 1</param>
	static void ResetRenderState(int textureSlotEnd);

	static ConstantBuffer frameBuffer_;
	static ConstantBuffer objectBuffer_;
	static std::unique_ptr<Material> blitMaterial_;
	static int whiteTexture_;
	static int drawCallCount_;
};
