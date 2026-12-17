#pragma once

#include <random>
#include <vector>
#include "Engine/Scene/Component.h"
#include "Game/Gimmick/DischargePanel.h"
#include "Game/Gimmick/FallingWeight.h"
#include "Game/Gimmick/FruitQuiz.h"
#include "Game/Gimmick/Gimmick.h"
#include "Game/Gimmick/LaserPillar.h"
#include "Game/Gimmick/LightWall.h"
#include "Game/Gimmick/RollingBall.h"
#include "Game/Gimmick/SweepLaser.h"

class GameObject;
class Scene;

// ギミックを出すときの難しさの倍率（タイムラインのイベントごとに変える）
struct SpawnOptions
{
	float warningScale = 1.0f;	// 予告の長さの倍率（小さいほど難しい）
	float speedScale = 1.0f;	// 速さの倍率（大きいほど難しい）
};

// ギミックを出す窓口（どのギミックを・どこに・どの強さで出すか）
// ギミックごとの設定（予告の長さ・速さなど）をまとめて持ち、ImGui で調整して JSON に保存する。
// 「いつ何を出すか」は GameDirector（JSON のタイムライン）が決める。ImGui から試すための自動出しも持つ。
// 床を使うギミック（重り・放電）は、安全なパネルが必ず 1 枚は残るように場所を選ぶ。
class GimmickSpawner : public Component
{
public:
	/// <summary>
	/// 作る（効果音用の AudioSource も付ける）
	/// </summary>
	/// <param name="scene">作るシーン</param>
	/// <param name="context">ギミックが使う、ゲームの中の物（sound は中で入れる）</param>
	/// <returns>GimmickSpawner</returns>
	static GimmickSpawner* Create(Scene& scene, const GimmickContext& context);

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ギミックが使う、ゲームの中の物</param>
	explicit GimmickSpawner(const GimmickContext& context);

	const char* GetTypeName() const override;
	void Awake() override;
	void Update() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 列の番号を、横の位置にする
	/// </summary>
	/// <param name="lane">列（0〜2）</param>
	/// <returns>横の位置（m。-6・0・6）</returns>
	static float GetLaneSide(int lane);

	/// <summary>
	/// 重りを、ばらばらなパネルに落とす（使われているパネルは避け、安全なパネルを 1 枚は残す）
	/// </summary>
	/// <param name="count">数</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnWeights(int count, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// 横レーザーを出す
	/// </summary>
	/// <param name="direction">進む向き</param>
	/// <param name="height">高さ</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnLaser(SWEEP_DIRECTION direction, LASER_HEIGHT height, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// 縦レーザー（光の柱）を出す
	/// </summary>
	/// <param name="direction">迫ってくる向き（横切る向きは、これと直角になる）</param>
	/// <param name="enterSide">最初に入ってくる側</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnPillar(SWEEP_DIRECTION direction, PILLAR_SIDE enterSide, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// 光の壁を出す
	/// </summary>
	/// <param name="direction">進む向き</param>
	/// <param name="holeSide">穴の横の位置（m。列の中心は -6・0・6）</param>
	/// <param name="holeHeight">穴の高さ</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnLightWall(SWEEP_DIRECTION direction, float holeSide, HOLE_HEIGHT holeHeight, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// クイズを出す（床に果物を見せ、テレビのお題と違うパネルを落とす）
	/// </summary>
	/// <param name="answerCount">正解のパネルの数（1〜3。0 以下なら設定の値）</param>
	/// <param name="isShuffle">覚えている途中で果物を入れ替えるか</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnQuiz(int answerCount = 0, bool isShuffle = false, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// 放電パネルを出す（使われているパネルは避け、安全なパネルを 1 枚は残す）
	/// </summary>
	/// <param name="pattern">並べ方</param>
	/// <param name="count">RANDOM のときの枚数</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnDischarge(DISCHARGE_PATTERN pattern, int count, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// 転がる鉄球を出す
	/// </summary>
	/// <param name="direction">転がる向き</param>
	/// <param name="laneSide">通る列の横の位置（m）</param>
	/// <param name="options">難しさの倍率</param>
	void SpawnBall(SWEEP_DIRECTION direction, float laneSide, const SpawnOptions& options = SpawnOptions());

	/// <summary>
	/// クイズの途中か（クイズの間は、ほかのギミックを出さない）
	/// </summary>
	/// <returns>途中なら true</returns>
	bool IsQuizRunning() const;

	/// <summary>
	/// 出ているギミックがあるか（クイズを始めてよいかを調べる）
	/// </summary>
	/// <returns>あれば true</returns>
	bool HasActiveGimmicks() const;

	/// <summary>
	/// 仮の自動出しを動かす / 止める（GameFlow がゲームの開始・終了で切り替える）
	/// </summary>
	/// <param name="isRunning">動かすなら true</param>
	void SetAutoRunning(bool isRunning);

	/// <summary>
	/// 出ているギミックを全部消す（クリアしたときなど）
	/// </summary>
	void ClearAll();

private:
	// 仮の自動出しの出し方（順番に回す）
	enum class DEMO_STEP
	{
		WEIGHTS,
		LOW_LASER,
		HIGH_LASER,
		PILLAR,
		LOW_HOLE_WALL,
		HIGH_HOLE_WALL,
		WEIGHTS_AND_LASER,
		TWO_PILLARS,
		QUIZ,
		DISCHARGE,
		BALL,
		COUNT,
	};

	/// <summary>
	/// ギミック用の GameObject を作り、出しているものの一覧に入れる
	/// </summary>
	/// <param name="name">名前</param>
	/// <returns>GameObject</returns>
	GameObject* CreateGimmickObject(const char* name);

	/// <summary>
	/// 仮の自動出しで、次の出し方を出す
	/// </summary>
	void SpawnDemoStep();

	/// <summary>
	/// 床を使うギミックの場所を、安全なように絞る
	/// 使われているパネル・落ちているパネルは外し、それでも安全なパネルが 1 枚も残らなければ、残るまで減らす。
	/// </summary>
	/// <param name="wanted">使いたいパネルの番号</param>
	/// <returns>使ってよいパネルの番号</returns>
	std::vector<int> FilterSafePanels(const std::vector<int>& wanted);

	/// <summary>
	/// パネルが、ほかのギミックに使われているか、落ちているか
	/// </summary>
	/// <param name="panelIndex">パネルの番号</param>
	/// <returns>使えなければ true</returns>
	bool IsPanelBusy(int panelIndex) const;

	/// <summary>
	/// ばらばらに選んだパネルの番号（重ならない）
	/// </summary>
	/// <param name="count">数</param>
	/// <returns>番号</returns>
	std::vector<int> PickPanels(int count);

	/// <summary>
	/// ばらばらに選んだ向き
	/// </summary>
	/// <returns>向き</returns>
	SWEEP_DIRECTION PickDirection();

	/// <summary>
	/// ばらばらに選んだ列の横の位置（-6・0・6 のどれか）
	/// </summary>
	/// <returns>横の位置（m）</returns>
	float PickLane();

	/// <summary>
	/// ばらばらに選んだ、縦レーザーが入ってくる側
	/// </summary>
	/// <returns>側</returns>
	PILLAR_SIDE PickPillarSide();

	/// <summary>
	/// 消えたギミックを一覧から外す
	/// </summary>
	void RemoveFinished();

	GimmickContext context_;
	WeightSettings weightSettings_;
	LaserSettings laserSettings_;
	PillarSettings pillarSettings_;
	LightWallSettings wallSettings_;
	QuizSettings quizSettings_;
	DischargeSettings dischargeSettings_;
	BallSettings ballSettings_;

	std::vector<GameObject*> activeGimmicks_;
	GameObject* quiz_ = nullptr;		// 出ているクイズ（無ければ nullptr）
	std::mt19937 random_;

	// 仮の自動出し
	bool isAutoRunning_ = false;
	float autoInterval_ = 3.5f;		// 出す間隔（秒）
	float autoTimer_ = 0.0f;
	int demoStep_ = 0;
	int weightCount_ = 2;			// 一度に落とす重りの数

	// ImGui で選ぶ値
	int debugDirection_ = 0;
	int debugLane_ = 1;
	int debugPillarSide_ = 0;
	int debugPattern_ = 0;
};
