#pragma once

#include "Engine/Math/Vector2.h"
#include "Engine/Scene/Component.h"

// 画面に重ねて描く UI の基底クラス（Unity の Canvas（Screen Space - Overlay）上の RectTransform + Graphic 相当）
// 位置は Transform ではなく、アンカー・位置・大きさ・基準点で決める（Unity の RectTransform と同じ考え方）。
//   アンカー：画面のどこを基準にするか（(0, 0) が左下、(1, 1) が右上）
//   位置    ：アンカーからのずれ（ピクセル。右・上が +）
//   基準点  ：自分の四角の中のどこをその位置に合わせるか（(0.5, 0.5) が中央）
// 位置・大きさ・文字の大きさは「基準解像度（高さ 720）」の単位で指定し、実際の画面の高さに合わせて拡大する
// （Unity の CanvasScaler「Scale With Screen Size」で高さに合わせるのと同じ）。解像度を変えても見た目の配置は変わらない。
// 3D の描画とポストエフェクトの後に、sortingOrder の小さい順に描く。
class UIElement : public Component
{
public:
	// 基準解像度の高さ（この高さのときに拡大率 1）
	static constexpr float REFERENCE_HEIGHT = 720.0f;

	UIElement();

	void OnInspectorGUI() override;

	/// <summary>
	/// 描く（Scene::RenderUI が呼ぶ）
	/// </summary>
	virtual void RenderUI() = 0;

	/// <summary>
	/// アンカーを設定する
	/// </summary>
	/// <param name="anchor">画面上の基準（(0, 0) が左下、(1, 1) が右上）</param>
	void SetAnchor(const Vector2& anchor);

	/// <summary>
	/// アンカーからの位置を設定する
	/// </summary>
	/// <param name="anchoredPosition">位置（ピクセル。右・上が +）</param>
	void SetAnchoredPosition(const Vector2& anchoredPosition);

	/// <summary>
	/// アンカーからの位置
	/// </summary>
	/// <returns>アンカーからの位置</returns>
	Vector2 GetAnchoredPosition() const;

	/// <summary>
	/// 大きさを設定する
	/// </summary>
	/// <param name="size">大きさ（ピクセル）</param>
	void SetSize(const Vector2& size);

	/// <summary>
	/// 大きさ
	/// </summary>
	/// <returns>大きさ</returns>
	Vector2 GetSize() const;

	/// <summary>
	/// 基準点を設定する
	/// </summary>
	/// <param name="pivot">自分の四角の中の基準（(0.5, 0.5) が中央）</param>
	void SetPivot(const Vector2& pivot);

	/// <summary>
	/// 描く順番を設定する（小さいほど先 = 奥）
	/// </summary>
	/// <param name="sortingOrder">順番</param>
	void SetSortingOrder(int sortingOrder);

	/// <summary>
	/// 描く順番
	/// </summary>
	/// <returns>描く順番</returns>
	int GetSortingOrder() const;

	/// <summary>
	/// 基準解像度から今の画面への拡大率
	/// </summary>
	/// <returns>拡大率（画面の高さ / 基準解像度の高さ）</returns>
	static float GetScale();

	/// <summary>
	/// 画面上の四角を求める（ピクセル。DxLib と同じく左上が原点）
	/// </summary>
	/// <param name="outLeft">左</param>
	/// <param name="outTop">上</param>
	/// <param name="outWidth">幅</param>
	/// <param name="outHeight">高さ</param>
	void GetScreenRect(float& outLeft, float& outTop, float& outWidth, float& outHeight) const;

private:
	Vector2 anchor_ = Vector2(0.5f, 0.5f);
	Vector2 anchoredPosition_;
	Vector2 size_ = Vector2(100.0f, 100.0f);
	Vector2 pivot_ = Vector2(0.5f, 0.5f);
	int sortingOrder_ = 0;
};
