#pragma once

#include <random>
#include <vector>
#include "Game/Gimmick/Gimmick.h"

class AudioSource;
class Transform;

// 放電パネルの設定（GimmickSpawner が JSON に保存し、ImGui で調整する）
struct DischargeSettings
{
	float warningTime = 1.6f;	// 予告の時間（秒）
	float activeTime = 0.7f;	// 放電している時間（秒）
	float safeHeight = 0.6f;	// パネルの上面からこの高さより上にいれば当たらない（m。跳べばかわせる）
	float knockback = 6.0f;		// 当たったときに外へ押し出す速さ（m/秒）
	int arcCount = 6;			// パネル 1 枚あたりの電気の筋の数
};

// 放電パネルの並べ方
enum class DISCHARGE_PATTERN
{
	RANDOM,		// ばらばらに数枚
	ROW,		// 横 1 列（手前から奥へ、どれか）
	COLUMN,		// 縦 1 列
	CROSS,		// 十字（真ん中の列と行）
	CHECKER,	// 市松（四隅と真ん中）
	RING,		// 外側の 8 枚（真ん中だけ安全）
	COUNT,
};

// 放電パネル：選ばれたパネルが黄色く点滅したあと放電する。乗っていたらダメージ
// 放電は床からなので、ちょうどいいときに跳んでいればかわせる（「逃げる」か「跳ぶ」かを選べる）。
class DischargePanel : public Gimmick
{
public:
	/// <summary>
	/// 並べ方から、放電するパネルの番号を決める
	/// </summary>
	/// <param name="pattern">並べ方</param>
	/// <param name="count">RANDOM のときの枚数</param>
	/// <param name="random">乱数</param>
	/// <returns>パネルの番号</returns>
	static std::vector<int> MakePattern(DISCHARGE_PATTERN pattern, int count, std::mt19937& random);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	/// <param name="settings">設定</param>
	/// <param name="panelIndices">放電するパネルの番号</param>
	DischargePanel(const GimmickContext& context, const DischargeSettings& settings, const std::vector<int>& panelIndices);

	const char* GetTypeName() const override;
	void Start() override;
	void OnDestroy() override;
	void Cancel() override;
	bool UsesPanel(int panelIndex) const override;

protected:
	void UpdateWarning(float progress, float deltaTime) override;
	void OnActivate() override;
	void UpdateActive(float time, float deltaTime) override;

private:
	// 電気の筋の色と明るさ
	static constexpr float ARC_RED = 1.0f;
	static constexpr float ARC_GREEN = 0.9f;
	static constexpr float ARC_BLUE = 0.25f;
	static constexpr float ARC_INTENSITY = 3.0f;
	static constexpr float ARC_THICKNESS = 0.13f;

	// 電気の筋を描き直す間隔（秒。速く変わるほどバチバチして見える）
	static constexpr float ARC_REFRESH_TIME = 0.05f;

	// 予告の終わりのこの割合から、小さな火花を見せ始める
	static constexpr float SPARK_START = 0.65f;

	// 放電中にパネルを光らせる間隔（秒）
	static constexpr float FLASH_INTERVAL = 0.12f;

	// 当たったときに上へ跳ねる速さ（m/秒）
	static constexpr float KNOCKBACK_UP = 6.0f;

	// 放電中の画面の揺れ
	static constexpr float SHAKE = 0.25f;

	/// <summary>
	/// 電気の筋を、ばらばらな位置に描き直す
	/// </summary>
	/// <param name="visibleRatio">見せる筋の割合（0〜1）</param>
	/// <param name="maxLength">筋の長さの上限（m）</param>
	void RefreshArcs(float visibleRatio, float maxLength);

	/// <summary>
	/// パネルを元の見た目に戻す
	/// </summary>
	void ResetPanels();

	DischargeSettings settings_;
	std::vector<int> panelIndices_;
	std::vector<Transform*> arcs_;
	std::mt19937 random_;
	float arcTimer_ = 0.0f;
	float flashTimer_ = 0.0f;
	AudioSource* loopSound_ = nullptr;
	bool hasReset_ = false;
};
