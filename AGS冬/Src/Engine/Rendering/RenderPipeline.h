#pragma once

#include <vector>

class PostEffect;

// 1 フレームの描画の流れをまとめる（Unity の描画パイプライン相当。今はビルトインのように固定の順番）
//
//   BeginScene  … ポストエフェクトがあれば別の画像（オフスクリーン）に、無ければ裏画面に描くよう切り替えて消す
//   （ここで Scene::Render が 3D を描く）
//   EndScene    … メインカメラのポストエフェクトを順にかけて裏画面に写す。
//                  デバッグ表示が 3D の前後関係を使えるよう、3D を描いたときの Z バッファを裏画面で使う
//   （ここでデバッグ表示を描く）
//   RestoreDepthBuffer … Z バッファを元に戻す
//   （この後に UI・フェード・ImGui を描く）
class RenderPipeline
{
public:
	/// <summary>
	/// 描画用の画像を作る（Application が DxLib の初期化後に呼ぶ）
	/// </summary>
	/// <param name="width">画面の幅</param>
	/// <param name="height">画面の高さ</param>
	/// <returns>作れたら true</returns>
	static bool Initialize(int width, int height);

	/// <summary>
	/// 描画用の画像を消す
	/// </summary>
	static void Finalize();

	/// <summary>
	/// 画面の大きさが変わったときに、画面と同じ大きさの画像を作り直す
	/// </summary>
	/// <param name="width">幅</param>
	/// <param name="height">高さ</param>
	/// <returns>作れたか</returns>
	static bool Resize(int width, int height);

	/// <summary>
	/// 3D を描く前に呼ぶ
	/// </summary>
	static void BeginScene();

	/// <summary>
	/// 3D を描いた後に呼ぶ（ポストエフェクトをかけて裏画面に写す）
	/// </summary>
	static void EndScene();

	/// <summary>
	/// デバッグ表示を描き終えたら呼ぶ（EndScene で借りた Z バッファを元に戻す）
	/// </summary>
	static void RestoreDepthBuffer();

	/// <summary>
	/// 画面の幅
	/// </summary>
	/// <returns>画面の幅</returns>
	static int GetWidth();

	/// <summary>
	/// 画面の高さ
	/// </summary>
	/// <returns>画面の高さ</returns>
	static int GetHeight();

	/// <summary>
	/// このフレームでかけたポストエフェクトの数
	/// </summary>
	/// <returns>このフレームでかけたポストエフェクトの数</returns>
	static int GetActiveEffectCount();

	/// <summary>
	/// ポストエフェクトを使うかを設定する（デバッグで効果を比べるとき用）
	/// </summary>
	/// <param name="isEnabled">使うなら true</param>
	static void SetPostEffectsEnabled(bool isEnabled);

	/// <summary>
	/// ポストエフェクトを使うか
	/// </summary>
	/// <returns>ポストエフェクトを使うなら true</returns>
	static bool IsPostEffectsEnabled();

private:
	/// <summary>
	/// メインカメラに付いている有効なポストエフェクトを集める
	/// </summary>
	static void CollectEffects();

	static int width_;
	static int height_;
	static int sceneScreen_;
	static int tempScreens_[2];
	static bool isOffscreen_;
	static bool isDepthBorrowed_;
	static bool isPostEffectsEnabled_;
	static std::vector<PostEffect*> effects_;
};
