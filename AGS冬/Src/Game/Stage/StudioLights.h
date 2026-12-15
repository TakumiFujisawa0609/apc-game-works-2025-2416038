#pragma once

#include <random>
#include "Engine/Math/Color.h"
#include "Engine/Scene/Component.h"

class Camera;
class Light;
class PanelGrid;
class TvScreen;

// 停電の段階
enum class BLACKOUT_STATE
{
	NORMAL,			// ふつう
	FLICKER_OUT,	// 消える前のちらつき
	DARK,			// 停電中
	FLICKER_IN,		// 戻るときのちらつき
};

// スタジオの照明（停電の演出）
// 停電すると、ライト・環境光・背景が暗くなり、自分で光るパネルとテレビだけが薄く光る。
// ギミックとは別に動くので、ほかのギミックと重ねて「見えにくい中で避ける」山場を作れる。
class StudioLights : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="light">スタジオのライト</param>
	/// <param name="camera">背景の色を変えるカメラ</param>
	/// <param name="grid">床</param>
	/// <param name="tv">テレビ</param>
	StudioLights(Light* light, Camera* camera, PanelGrid* grid, TvScreen* tv);

	const char* GetTypeName() const override;
	void Start() override;
	void Update() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 停電させる（ちらついて消え、時間がたつとまたちらついて戻る）
	/// </summary>
	/// <param name="duration">暗い時間（秒）</param>
	void StartBlackout(float duration);

	/// <summary>
	/// すぐに明かりを戻す（タイムラインを飛ばしたときなど）
	/// </summary>
	void Restore();

	/// <summary>
	/// 停電しているか（ちらついている間も含む）
	/// </summary>
	/// <returns>停電していれば true</returns>
	bool IsBlackout() const;

private:
	// ちらつく時間（秒）と、ちらつきの 1 回の長さの範囲（秒）
	static constexpr float FLICKER_OUT_TIME = 0.9f;
	static constexpr float FLICKER_IN_TIME = 0.6f;
	static constexpr float FLICKER_MIN = 0.04f;
	static constexpr float FLICKER_MAX = 0.14f;

	/// <summary>
	/// 暗さを入れる
	/// </summary>
	/// <param name="darkness">暗さ（0：ふつう 〜 1：停電）</param>
	void Apply(float darkness);

	Light* light_ = nullptr;
	Camera* camera_ = nullptr;
	PanelGrid* grid_ = nullptr;
	TvScreen* tv_ = nullptr;

	// ふつうのときの明るさ（Start で覚える）
	Color lightColor_;
	Color ambientColor_;
	Color backgroundColor_;

	BLACKOUT_STATE state_ = BLACKOUT_STATE::NORMAL;
	float stateTimer_ = 0.0f;
	float darkTime_ = 0.0f;
	float flickerTimer_ = 0.0f;
	bool isFlickerDark_ = false;
	std::mt19937 random_;

	// 調整用パラメータ（停電中に残す明るさの割合）
	float lightLevel_ = 0.05f;		// ライト
	float ambientLevel_ = 0.12f;	// 環境光
	float backgroundLevel_ = 0.25f;	// 背景
	float panelLevel_ = 0.4f;		// パネル
	float tvLevel_ = 0.55f;			// テレビ
	float testDuration_ = 8.0f;		// ImGui で試すときの長さ（秒）
};
