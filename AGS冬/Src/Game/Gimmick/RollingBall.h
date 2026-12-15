#pragma once

#include "Game/Gimmick/Gimmick.h"

class Transform;

// 鉄球の設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct BallSettings
{
	float warningTime = 1.5f;	// 予告の時間（秒）
	float speed = 9.0f;			// 転がる速さ（m/秒）
	float diameter = 4.4f;		// 直径（m。列の幅は 6 m。跳んでも越えられない大きさ）
	float knockback = 10.0f;	// 当たったときに横へはじく速さ（m/秒）
	float shake = 0.35f;		// 転がり始めたときの揺れ
};

// 転がる鉄球：大きな鉄球が、床の 1 列に沿って端から端まで転がってくる
// 跳んでは越えられないので、隣の列へ逃げる。予告では、通る列のパネルが橙に点滅し、端に鉄球が現れる。
class RollingBall : public Gimmick
{
public:
	// 鉄球のモデル（旧版の素材で、使われていなかったもの）
	static constexpr const char* MODEL_PATH = "Resource/Model/Gimmick/Ball.mv1";

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="direction">転がる向き</param>
	/// <param name="laneSide">通る列の横の位置（m。-6・0・6）</param>
	RollingBall(const GimmickContext& context, const BallSettings& settings, SWEEP_DIRECTION direction, float laneSide);

	const char* GetTypeName() const override;
	void Start() override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;
	void UpdateFinish(float progress, float deltaTime) override;

private:
	// 予告の色（橙）
	static constexpr float WARNING_RED = 1.0f;
	static constexpr float WARNING_GREEN = 0.45f;
	static constexpr float WARNING_BLUE = 0.1f;

	// 鉄球の色（モデルが白いので、暗い鉄の色をかける）
	static constexpr float BALL_RED = 0.28f;
	static constexpr float BALL_GREEN = 0.29f;
	static constexpr float BALL_BLUE = 0.33f;

	// 予告の間、端で小さく揺れる幅（m。「今にも転がってくる」）
	static constexpr float WOBBLE_DISTANCE = 0.25f;

	// 当たったときに前と上へ押す速さ（m/秒）
	static constexpr float KNOCKBACK_FORWARD = 4.0f;
	static constexpr float KNOCKBACK_UP = 4.0f;

	// 床を抜けたあと、落ちていく速さ（m/秒）
	static constexpr float FALL_SPEED = 12.0f;

	/// <summary>
	/// 進んだ距離の位置に置き、その分だけ転がす
	/// </summary>
	/// <param name="travel">床の中心から、進む向きに測った位置（m）</param>
	void PlaceAt(float travel);

	BallSettings settings_;
	SWEEP_DIRECTION direction_ = SWEEP_DIRECTION::POSITIVE_X;
	float laneSide_ = 0.0f;
	float radius_ = 2.2f;
	Vector3 forward_;
	Vector3 side_;
	float travel_ = 0.0f;
	float startTravel_ = 0.0f;
	Transform* pivot_ = nullptr;	// 鉄球の中心（ここを回して転がす）
};
