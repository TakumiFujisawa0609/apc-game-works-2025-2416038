#pragma once

#include "Engine/Scene/Component.h"

class Material;

// ポストエフェクトの基底クラス（Unity（ビルトイン）の Camera に付ける OnRenderImage 相当）
// メインカメラと同じ GameObject に付けると、付けた順に画面全体へかかる。
// 継承して Render() で「source の画像を加工して destination に描く」処理を書く。
// 加工はシェーダー（Src/Engine/Shader/PostEffect/ の 〜PS.hlsl）で書き、Blit(source, destination, material) で描く。
// シェーダーだけで済むなら、C++ を書かずに ShaderPostEffect を使える。
class PostEffect : public Component
{
public:
	PostEffect();
	~PostEffect() override;

	/// <summary>
	/// エフェクトをかける（RenderPipeline が呼ぶ）
	/// source と destination は画面と同じ大きさの描画可能な画像（MakeScreen したもの）で、別のもの。
	/// 終わったときの描画先はどこでもよい（RenderPipeline が戻す）。
	/// </summary>
	/// <param name="source">元の画像</param>
	/// <param name="destination">結果を描く画像</param>
	virtual void Render(int source, int destination) = 0;

protected:
	/// <summary>
	/// 画像をそのまま別の画像に写す
	/// </summary>
	/// <param name="source">元の画像</param>
	/// <param name="destination">写し先</param>
	static void Blit(int source, int destination);

	/// <summary>
	/// 画像をシェーダーで加工して別の画像に描く（source はシェーダーの _MainTex に入る）
	/// </summary>
	/// <param name="source">元の画像</param>
	/// <param name="destination">描く先</param>
	/// <param name="material">マテリアル</param>
	static void Blit(int source, int destination, const Material& material);

	/// <summary>
	/// 画面の大きさを取得する
	/// </summary>
	/// <param name="outWidth">幅</param>
	/// <param name="outHeight">高さ</param>
	static void GetScreenSize(int& outWidth, int& outHeight);
};
