#pragma once

#include "Game/Gimmick/Gimmick.h"

class Material;

// 光の壁の穴の高さ
enum class HOLE_HEIGHT
{
	LOW,	// 下の方（立ったまま通る。跳ぶと頭が当たる）
	HIGH,	// 上の方（跳んで通る）
};

// 光の壁の設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct LightWallSettings
{
	float warningTime = 1.6f;		// 予告の時間（秒）
	float speed = 5.5f;				// 進む速さ（m/秒）
	float wallHeight = 4.5f;		// 壁の高さ（m）
	float thickness = 0.3f;			// 壁の厚さ（m）
	float holeRadius = 1.25f;		// 穴の半径（m）
	float lowHoleHeight = 1.0f;		// 下の穴の中心の高さ（m）
	float highHoleHeight = 2.55f;	// 上の穴の中心の高さ（m。ジャンプの頂点 1.6 m で体がちょうど収まる）
	float tolerance = 0.25f;		// 体が穴からはみ出してもよい量（m。ぎりぎりで当たると理不尽に感じるので甘くする）
	float knockback = 8.0f;			// 当たったときに押し出す速さ（m/秒）
};

// 光の壁：半透明の光の壁が床の端から迫ってくる。壁には丸い穴が 1 つだけ空いている
// 穴が下にあれば立ったまま、上にあれば跳んで通る。穴のある列へ動いて、高さも合わせる。
// 予告：出てくる側に壁が薄く現れ、穴のある列のパネルが緑に光る → 進む → 反対側へ抜けて消える
class LightWall : public Gimmick
{
public:
	// 壁のシェーダー
	static constexpr const char* SHADER_NAME = "LightWall";

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="direction">進む向き</param>
	/// <param name="holeSide">穴の横の位置（m。床の中心から、進む向きの右手側へ。列の中心は -6・0・6）</param>
	/// <param name="holeHeight">穴の高さ</param>
	LightWall(const GimmickContext& context, const LightWallSettings& settings, SWEEP_DIRECTION direction, float holeSide, HOLE_HEIGHT holeHeight);

	const char* GetTypeName() const override;
	void Start() override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void UpdateActive(float time, float deltaTime) override;
	void UpdateFinish(float progress, float deltaTime) override;

private:
	// 壁の横幅（m。床の幅 18 m より少し広く）
	static constexpr float WALL_WIDTH = 19.0f;

	// 消えるのにかける時間（秒）
	static constexpr float FADE_TIME = 0.4f;

	// 予告の間に、穴のある列を光らせる間隔（秒）と、1 回の光の長さ（秒）
	static constexpr float GUIDE_INTERVAL = 0.4f;
	static constexpr float GUIDE_FLASH_TIME = 0.3f;

	// 予告の間の壁の濃さ（発動中を 1 として）
	static constexpr float WARNING_APPEAR = 0.45f;

	// 当たったときに上へ跳ねる速さ（m/秒）
	static constexpr float KNOCKBACK_UP = 3.0f;

	/// <summary>
	/// プレイヤーの体が穴の中に収まっているか
	/// </summary>
	/// <param name="foot">足もとの位置</param>
	/// <returns>収まっていれば true</returns>
	bool IsInsideHole(const Vector3& foot) const;

	/// <summary>
	/// 穴のある列のパネルを光らせる
	/// </summary>
	void FlashGuidePanels();

	/// <summary>
	/// 壁の位置と見た目を入れる
	/// </summary>
	/// <param name="appear">濃さ（0〜1）</param>
	/// <param name="danger">発動中なら 1</param>
	void ApplyWall(float appear, float danger);

	LightWallSettings settings_;
	SWEEP_DIRECTION direction_ = SWEEP_DIRECTION::POSITIVE_X;
	HOLE_HEIGHT holeHeightType_ = HOLE_HEIGHT::LOW;
	float holeSide_ = 0.0f;
	float holeHeight_ = 1.0f;
	Vector3 forward_;
	Vector3 side_;
	float travel_ = 0.0f;		// 床の中心から、進む向きに測った位置（m）
	float guideTimer_ = 0.0f;
	Material* material_ = nullptr;
};
