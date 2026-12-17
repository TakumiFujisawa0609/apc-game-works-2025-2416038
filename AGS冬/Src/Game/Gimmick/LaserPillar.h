#pragma once

#include "Game/Gimmick/Gimmick.h"

class AudioSource;
class Material;

// 縦レーザーの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct PillarSettings
{
	float warningTime = 1.2f;	// 予告の時間（秒）
	float speed = 5.0f;			// 迫ってくる速さ（m/秒。往復の中心の線に沿った速さで、横の動きは含まない）
	float swayWidth = 3.5f;		// 横の往復の幅（m。中心の線から片側へ動く距離。0 なら一直線）
	float swayLength = 11.0f;	// 1 往復する間に前へ進む距離（m。短いほど細かく速く往復する）
	float radius = 0.45f;		// 柱の半径（m）
	float height = 7.0f;		// 柱の高さ（m。跳んでもかわせない高さ）
	float knockback = 7.0f;		// 当たったときに横へ押し出す速さ（m/秒）
};

// 縦レーザー（光の柱）：床から立つ細い光の柱が、左右に往復しながら床の端から端へ迫ってくる
// 往復は時間ではなく進んだ距離で決める（速さを変えても通り道の形が変わらず、予告のパネルとずれない）。
// 跳んではかわせないので、横へ動いてかわす。横レーザーと重ねると「跳ぶ」と「動く」を同時に求められる。
// 予告：通り道のパネルが橙に点滅し、出てくる位置に暗い柱が現れる → 進む → 反対側へ抜けて消える
class LaserPillar : public Gimmick
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="direction">進む向き</param>
	/// <param name="startSide">出てくるときの、往復の中心の横の位置（m。床の中心から、進む向きの右手側へ。床からはみ出すなら内側へ寄せる）</param>
	/// <param name="endSide">抜けるときの、往復の中心の横の位置（m）</param>
	LaserPillar(const GimmickContext& context, const PillarSettings& settings, SWEEP_DIRECTION direction, float startSide, float endSide);

	const char* GetTypeName() const override;
	void Start() override;
	void OnDestroy() override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;
	void UpdateFinish(float progress, float deltaTime) override;

private:
	// 消えるのにかける時間（秒）
	static constexpr float FADE_TIME = 0.3f;

	// 通り道のパネルを探すときに調べる点の数
	static constexpr int PATH_SAMPLES = 96;

	// 当たったときに上へ跳ねる速さ（m/秒）
	static constexpr float KNOCKBACK_UP = 3.0f;

	/// <summary>
	/// 道のりの割合から、床の上の位置を求める（中心の線の上の位置に、横の往復を足す）
	/// </summary>
	/// <param name="t">割合（0: 出てくる位置 〜 1: 抜ける位置）</param>
	/// <returns>位置（y は 0）</returns>
	Vector3 GetPathPoint(float t) const;

	/// <summary>
	/// 柱の明るさの段階を入れる
	/// </summary>
	/// <param name="charge">0: 予告 〜 1: 発射</param>
	/// <param name="intensityScale">明るさの倍率</param>
	void ApplyCharge(float charge, float intensityScale);

	PillarSettings settings_;
	SWEEP_DIRECTION direction_ = SWEEP_DIRECTION::POSITIVE_X;
	Vector3 start_;				// 往復の中心の線の始め
	Vector3 end_;				// 往復の中心の線の終わり
	float pathLength_ = 1.0f;	// 往復の中心の線の長さ（m）
	float distance_ = 0.0f;		// 中心の線に沿って進んだ距離（m）
	float swaySign_ = 1.0f;		// 最初に動く向き（+1: 進む向きの右手側、-1: 左手側）
	Material* material_ = nullptr;
	AudioSource* loopSound_ = nullptr;
};
