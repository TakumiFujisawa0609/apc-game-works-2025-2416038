#pragma once

#include <vector>
#include "Game/Gimmick/Gimmick.h"

class AudioSource;
class Material;

// 横レーザーの高さ
enum class LASER_HEIGHT
{
	LOW,	// 低い（跳んでかわす）
	HIGH,	// 高い（跳ばずにやり過ごす。跳ぶと当たる）
};

// 横レーザーの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct LaserSettings
{
	float warningTime = 1.3f;	// 予告の時間（秒）
	float speed = 7.5f;			// 進む速さ（m/秒）
	float lowHeight = 0.4f;		// 低いレーザーの高さ（m。床から中心まで）
	float highHeight = 1.75f;	// 高いレーザーの高さ（m。立っていれば頭の上を通り、跳ぶと当たる）
	float thickness = 0.25f;	// 太さ（m）
	float knockback = 6.0f;		// 当たったときに押し出す速さ（m/秒）
};

// 横レーザー：床の端から反対の端まで、横一直線のレーザーが進んでくる（4 方向）
// 低いレーザーは跳んでかわし、高いレーザーは跳ばずにやり過ごす。「跳ぶか、跳ばないか」を読ませるギミック。
// 予告：出てくる側の端にレーザーが暗くちらつきながら現れ、その側の列のパネルが点滅する → 発射して進む → 反対側へ抜けて消える
class SweepLaser : public Gimmick
{
public:
	// 発射口のモデル（旧版でレーザーに使っていた赤い球）
	static constexpr const char* EMITTER_MODEL_PATH = "Resource/Model/Gimmick/Laser.mv1";

	// ビームのシェーダー
	static constexpr const char* BEAM_SHADER_NAME = "EnergyBeam";

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="direction">進む向き</param>
	/// <param name="height">高さ</param>
	SweepLaser(const GimmickContext& context, const LaserSettings& settings, SWEEP_DIRECTION direction, LASER_HEIGHT height);

	const char* GetTypeName() const override;
	void Start() override;
	void OnDestroy() override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;
	void UpdateFinish(float progress, float deltaTime) override;

private:
	// ビームの長さ（m。床の幅 18 m より少し長く）
	static constexpr float BEAM_LENGTH = 21.0f;

	// 発射口の球の大きさ（m）
	static constexpr float EMITTER_SIZE = 0.8f;

	// 消えるのにかける時間（秒）
	static constexpr float FADE_TIME = 0.3f;

	// 低いレーザーに当たったときに上へ跳ねる速さ（m/秒）
	static constexpr float KNOCKBACK_UP = 4.0f;

	/// <summary>
	/// ビームの明るさの段階を入れる
	/// </summary>
	/// <param name="charge">0: 予告 〜 1: 発射</param>
	/// <param name="intensityScale">明るさの倍率（消えるときに下げる）</param>
	void ApplyCharge(float charge, float intensityScale);

	LaserSettings settings_;
	SWEEP_DIRECTION direction_ = SWEEP_DIRECTION::POSITIVE_X;
	LASER_HEIGHT heightType_ = LASER_HEIGHT::LOW;
	float height_ = 0.4f;
	Vector3 forward_;
	float travel_ = 0.0f;					// 床の中心から、進む向きに測った位置（m）
	Material* beamMaterial_ = nullptr;
	AudioSource* loopSound_ = nullptr;
};
