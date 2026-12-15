#pragma once

#include "Engine/Math/Vector2.h"
#include "Engine/Scene/Component.h"

class Camera;
class Image;
class Scene;
class Transform;
class TvScreen;

// テレビが画面の外にあるとき、新しいお題（予告カード・クイズのお題）が出たら、画面のふちに矢印を出してテレビの方向を指す
// 3 人称のカメラでは後ろのテレビが見えないので、「今テレビを見るべき」ことに気づけるようにする。
// テレビが画面に入ってしばらく見えたら（見たとみなして）矢印を消す。見なくても WATCH_TIME で消える。
class TvIndicator : public Component
{
public:
	/// <summary>
	/// 作る（矢印とテレビの絵の Image も作る）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="parent">UI の親</param>
	/// <param name="tv">テレビ</param>
	/// <param name="camera">見ているカメラ</param>
	/// <returns>TvIndicator</returns>
	static TvIndicator* Create(Scene& scene, Transform* parent, TvScreen* tv, Camera* camera);

	/// <summary>
	/// 矢印とテレビの絵を、先に読み込んでおく
	/// </summary>
	static void Preload();

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="tv">テレビ</param>
	/// <param name="camera">見ているカメラ</param>
	/// <param name="arrow">矢印</param>
	/// <param name="icon">テレビの絵</param>
	TvIndicator(TvScreen* tv, Camera* camera, Image* arrow, Image* icon);

	const char* GetTypeName() const override;
	void Start() override;
	void LateUpdate() override;
	void OnInspectorGUI() override;

private:
	// 画像
	static constexpr const char* ARROW_TEXTURE = "Resource/Texture/UI/TvArrow.png";
	static constexpr const char* ICON_TEXTURE = "Resource/Texture/UI/TvIcon.png";

	// 大きさ（基準解像度の単位）
	static constexpr float ARROW_SIZE = 84.0f;
	static constexpr float ICON_SIZE = 72.0f;

	// 画面のふちからの余白と、矢印からテレビの絵までの距離（基準解像度の単位）
	static constexpr float EDGE_MARGIN = 70.0f;
	static constexpr float ICON_DISTANCE = 78.0f;

	// 新しいお題が出てから、見るのを待つ時間（秒）
	static constexpr float WATCH_TIME = 6.0f;

	// テレビがこの時間画面に入っていたら、見たとみなす（秒）
	static constexpr float SEEN_TIME = 0.3f;

	// 画面の中とみなす範囲（画面の端を 1 としたときの割合。ふちぎりぎりは見えたうちに入れない）
	static constexpr float ON_SCREEN_RATIO = 0.85f;

	// 矢印の脈打ち（速さと大きさ）
	static constexpr float PULSE_SPEED = 9.0f;
	static constexpr float PULSE_SCALE = 0.12f;

	/// <summary>
	/// 矢印とテレビの絵を、出す / 隠す
	/// </summary>
	/// <param name="isVisible">出すなら true</param>
	void SetVisible(bool isVisible);

	/// <summary>
	/// テレビの方向（画面の中心から見た向き。右・上が +）と、画面に入っているかを調べる
	/// </summary>
	/// <param name="outDirection">向き（正規化済み）</param>
	/// <returns>画面に入っていれば true</returns>
	bool FindDirection(Vector2& outDirection) const;

	TvScreen* tv_ = nullptr;
	Camera* camera_ = nullptr;
	Image* arrow_ = nullptr;
	Image* icon_ = nullptr;
	int lastVersion_ = 0;
	float watchTimer_ = 0.0f;	// 見るのを待っている残り時間（0 以下なら待っていない）
	float seenTimer_ = 0.0f;	// 続けて画面に入っている時間
	float pulseTime_ = 0.0f;
};
