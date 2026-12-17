#pragma once

#include <vector>
#include "Game/Gimmick/Gimmick.h"

class AudioSource;
class Material;

// 縦レーザーが入ってくる側（進む向きに対して）
enum class PILLAR_SIDE
{
	LEFT,
	RIGHT,
	COUNT,
};

// 縦レーザーの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct PillarSettings
{
	float warningTime = 1.2f;	// 予告の時間（秒）
	float speed = 12.0f;		// 動く速さ（m/秒。プレイヤーの走る速さは 6）
	int sweepCount = 3;			// 床を横切る回数（3 ならパネルの列ごとに 1 回ずつ）
	float radius = 0.45f;		// 柱の半径（m）
	float height = 7.0f;		// 柱の高さ（m。跳んでもかわせない高さ）
	float knockback = 7.0f;		// 当たったときに横へ押し出す速さ（m/秒）
};

// 縦レーザー（光の柱）：床から立つ細い光の柱が、床の端から端まで真横に往復しながら、1 列ずつ迫ってくる
// 通り道は直角に曲がる折れ線：横切る → 床の端で前へ進む → 逆向きに横切る → …（斜めには動かない）
// 跳んではかわせないので、柱が通り過ぎた後の列へ移ってかわす。横レーザーと重ねると「跳ぶ」と「動く」を同時に求められる。
// 予告：1 列目のパネルが橙に点滅し、出てくる位置に暗い柱が現れる。2 列目からは、1 つ前の列を横切っている間に点滅する
class LaserPillar : public Gimmick
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="direction">迫ってくる向き（横切る向きは、これと直角になる）</param>
	/// <param name="enterSide">最初に入ってくる側</param>
	LaserPillar(const GimmickContext& context, const PillarSettings& settings, SWEEP_DIRECTION direction, PILLAR_SIDE enterSide);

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

	// 1 回横切る間に、下のパネルを探すために調べる点の数
	static constexpr int SWEEP_SAMPLES = 12;

	// 当たったときに上へ跳ねる速さ（m/秒）
	static constexpr float KNOCKBACK_UP = 3.0f;

	/// <summary>
	/// 通り道の曲がり角を並べる（偶数番の線が「横切る」、奇数番の線が「前へ進む」になる）
	/// </summary>
	/// <param name="enterSide">最初に入ってくる側</param>
	void BuildPath(PILLAR_SIDE enterSide);

	/// <summary>
	/// 通り道に沿って進める
	/// </summary>
	/// <param name="distance">進む距離（m）</param>
	void MoveAlongPath(float distance);

	/// <summary>
	/// 通り道の終わりまで来たか
	/// </summary>
	/// <returns>来ていれば true</returns>
	bool IsPathFinished() const;

	/// <summary>
	/// 今横切っている列の、次の列を予告する（最後の列なら何もしない）
	/// </summary>
	void WarnNextSweep();

	/// <summary>
	/// 横切る列のパネルを点滅させる
	/// </summary>
	/// <param name="sweepIndex">何回目の横切りか（0 から。回数を超えていたら何もしない）</param>
	/// <param name="duration">点滅の時間（秒）</param>
	/// <param name="isOverwriting">すでに警告が出ているパネルにも上書きするか（途中で重りなどの警告を消さないよう、2 列目からは false）</param>
	void ShowSweepWarning(int sweepIndex, float duration, bool isOverwriting);

	/// <summary>
	/// 柱の明るさの段階を入れる
	/// </summary>
	/// <param name="charge">0: 予告 〜 1: 発射</param>
	/// <param name="intensityScale">明るさの倍率</param>
	void ApplyCharge(float charge, float intensityScale);

	PillarSettings settings_;
	SWEEP_DIRECTION direction_ = SWEEP_DIRECTION::POSITIVE_X;
	std::vector<Vector3> path_;	// 通り道の曲がり角（y は 0）
	int segmentIndex_ = 0;		// 今いる線の番号（path_ の何番から次へ向かっているか）
	Vector3 position_;			// 柱の位置（y は 0）
	Material* material_ = nullptr;
	AudioSource* loopSound_ = nullptr;
};
