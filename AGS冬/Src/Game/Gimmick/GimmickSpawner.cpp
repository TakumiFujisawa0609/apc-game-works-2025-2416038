#include "Game/Gimmick/GimmickSpawner.h"

#include <algorithm>
#include <nlohmann/json.hpp>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Game/Stage/Panel.h"
#include "Game/Stage/PanelGrid.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// 列の横の位置（m）
	const float LANES[] = { -PanelGrid::SPACING, 0.0f, PanelGrid::SPACING };
	constexpr int LANE_COUNT = 3;

	// 仮の自動出しの表示名
	const char* const DEMO_STEP_NAMES[] = { "重り", "低い横レーザー", "高い横レーザー", "縦レーザー", "光の壁（下の穴）", "光の壁（上の穴）", "重り＋横レーザー", "縦レーザー 2 本", "クイズ", "放電パネル", "鉄球" };

	// 重りを同時に落とせる最大の数（全部のパネルに落とすと逃げ場がなくなるので、1 枚は残す）
	constexpr int MAX_WEIGHT_COUNT = PanelGrid::PANEL_COUNT - 1;

	// 縦レーザーが床を横切る回数の上限
	constexpr int MAX_PILLAR_SWEEP_COUNT = 6;

	// 放電の並べ方の表示名（DISCHARGE_PATTERN の順）
	const char* const PATTERN_NAMES[] = { "ばらばら", "横 1 列", "縦 1 列", "十字", "市松", "外周" };

	/// <summary>
	/// 倍率を 0 より大きい値にする（0 で割らないように）
	/// </summary>
	/// <param name="scale">倍率</param>
	/// <returns>直した倍率</returns>
	float SafeScale(float scale)
	{
		return Mathf::Max(scale, 0.1f);
	}

	/// <summary>
	/// 値を JSON から読む（無ければそのまま）
	/// </summary>
	/// <param name="json">JSON</param>
	/// <param name="key">名前</param>
	/// <param name="value">読み込む先</param>
	void ReadFloat(const nlohmann::json& json, const char* key, float& value)
	{
		value = json.value(key, value);
	}
}

GimmickSpawner* GimmickSpawner::Create(Scene& scene, const GimmickContext& context)
{
	GameObject* owner = scene.CreateGameObject("Gimmicks");
	GimmickContext withSound = context;
	withSound.sound = owner->AddComponent<AudioSource>(nullptr, AUDIO_GROUP::SE);
	return owner->AddComponent<GimmickSpawner>(withSound);
}

GimmickSpawner::GimmickSpawner(const GimmickContext& context)
	: context_(context)
	, random_(std::random_device{}())
{
}

const char* GimmickSpawner::GetTypeName() const
{
	return "GimmickSpawner";
}

void GimmickSpawner::Awake()
{
	LoadParameters();
}

void GimmickSpawner::Update()
{
	RemoveFinished();
	// クイズの間は、ほかのギミックを出さない（床が落ちるのと重なると、避けようがなくなる）
	if (!isAutoRunning_ || IsQuizRunning())
	{
		return;
	}
	autoTimer_ -= Time::GetDeltaTime();
	if (autoTimer_ > 0.0f)
	{
		return;
	}
	// クイズは、ほかのギミックが全部終わってから始める（重りが置かれたパネルが落ちたりしないように）
	if (static_cast<DEMO_STEP>(demoStep_) == DEMO_STEP::QUIZ && !activeGimmicks_.empty())
	{
		return;
	}
	autoTimer_ = autoInterval_;
	SpawnDemoStep();
}

void GimmickSpawner::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("出ているギミック: %d", static_cast<int>(activeGimmicks_.size()));
	if (ImGui::Button("全部消す"))
	{
		ClearAll();
	}

	if (ImGui::CollapsingHeader("仮の自動出し", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("動かす", &isAutoRunning_);
		ImGui::SliderFloat("間隔(秒)", &autoInterval_, 1.0f, 10.0f);
		ImGui::SliderInt("重りの数", &weightCount_, 1, MAX_WEIGHT_COUNT);
		ImGui::Text("次: %s", DEMO_STEP_NAMES[demoStep_]);
	}

	if (ImGui::CollapsingHeader("すぐ出す", ImGuiTreeNodeFlags_DefaultOpen))
	{
		const char* directionNames[] = { "左 → 右", "右 → 左", "手前 → 奥", "奥 → 手前" };
		const char* laneNames[] = { "左の列", "真ん中の列", "右の列" };
		ImGui::Combo("向き", &debugDirection_, directionNames, static_cast<int>(SWEEP_DIRECTION::COUNT));
		ImGui::Combo("列", &debugLane_, laneNames, LANE_COUNT);
		const char* pillarSideNames[] = { "左から", "右から" };
		ImGui::Combo("入る側（縦レーザー）", &debugPillarSide_, pillarSideNames, static_cast<int>(PILLAR_SIDE::COUNT));
		const SWEEP_DIRECTION direction = static_cast<SWEEP_DIRECTION>(debugDirection_);
		if (ImGui::Button("重り"))
		{
			SpawnWeights(weightCount_);
		}
		ImGui::SameLine();
		if (ImGui::Button("低いレーザー"))
		{
			SpawnLaser(direction, LASER_HEIGHT::LOW);
		}
		ImGui::SameLine();
		if (ImGui::Button("高いレーザー"))
		{
			SpawnLaser(direction, LASER_HEIGHT::HIGH);
		}
		if (ImGui::Button("縦レーザー"))
		{
			SpawnPillar(direction, static_cast<PILLAR_SIDE>(debugPillarSide_));
		}
		ImGui::SameLine();
		if (ImGui::Button("壁（下の穴）"))
		{
			SpawnLightWall(direction, LANES[debugLane_], HOLE_HEIGHT::LOW);
		}
		ImGui::SameLine();
		if (ImGui::Button("壁（上の穴）"))
		{
			SpawnLightWall(direction, LANES[debugLane_], HOLE_HEIGHT::HIGH);
		}
		if (ImGui::Button("クイズ") && !IsQuizRunning())
		{
			SpawnQuiz();
		}
		ImGui::SameLine();
		if (ImGui::Button("クイズ（入れ替え）") && !IsQuizRunning())
		{
			SpawnQuiz(0, true);
		}
		ImGui::Combo("放電の並べ方", &debugPattern_, PATTERN_NAMES, static_cast<int>(DISCHARGE_PATTERN::COUNT));
		if (ImGui::Button("放電"))
		{
			SpawnDischarge(static_cast<DISCHARGE_PATTERN>(debugPattern_), weightCount_);
		}
		ImGui::SameLine();
		if (ImGui::Button("鉄球"))
		{
			SpawnBall(direction, LANES[debugLane_]);
		}
	}

	if (ImGui::CollapsingHeader("重り"))
	{
		ImGui::PushID("Weight");
		ImGui::SliderFloat("予告(秒)", &weightSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("落ちる高さ(m)", &weightSettings_.fallHeight, 5.0f, 40.0f);
		ImGui::SliderFloat("落ちる時間(秒)", &weightSettings_.fallTime, 0.1f, 1.5f);
		ImGui::SliderFloat("置かれる時間(秒)", &weightSettings_.stayTime, 0.0f, 3.0f);
		ImGui::SliderFloat("沈む時間(秒)", &weightSettings_.sinkTime, 0.1f, 2.0f);
		ImGui::SliderFloat("横幅(m)", &weightSettings_.size, 2.0f, 5.7f);
		ImGui::SliderFloat("吹き飛ばし", &weightSettings_.knockback, 0.0f, 20.0f);
		ImGui::SliderFloat("揺れ", &weightSettings_.shake, 0.0f, 1.0f);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("横レーザー"))
	{
		ImGui::PushID("Laser");
		ImGui::SliderFloat("予告(秒)", &laserSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("速さ(m/秒)", &laserSettings_.speed, 1.0f, 20.0f);
		ImGui::SliderFloat("低い高さ(m)", &laserSettings_.lowHeight, 0.1f, 1.0f);
		ImGui::SliderFloat("高い高さ(m)", &laserSettings_.highHeight, 1.2f, 3.0f);
		ImGui::SliderFloat("太さ(m)", &laserSettings_.thickness, 0.05f, 0.8f);
		ImGui::SliderFloat("吹き飛ばし", &laserSettings_.knockback, 0.0f, 20.0f);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("縦レーザー"))
	{
		ImGui::PushID("Pillar");
		ImGui::SliderFloat("予告(秒)", &pillarSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("動く速さ(m/秒)", &pillarSettings_.speed, 1.0f, 30.0f);
		ImGui::SliderInt("横切る回数", &pillarSettings_.sweepCount, 1, MAX_PILLAR_SWEEP_COUNT);
		ImGui::SliderFloat("半径(m)", &pillarSettings_.radius, 0.1f, 1.5f);
		ImGui::SliderFloat("高さ(m)", &pillarSettings_.height, 3.0f, 15.0f);
		ImGui::SliderFloat("吹き飛ばし", &pillarSettings_.knockback, 0.0f, 20.0f);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("クイズ"))
	{
		ImGui::PushID("Quiz");
		ImGui::SliderFloat("覚える時間(秒)", &quizSettings_.memorizeTime, 1.0f, 10.0f);
		ImGui::SliderFloat("動く時間(秒)", &quizSettings_.answerTime, 1.0f, 10.0f);
		ImGui::SliderFloat("落ちている時間(秒)", &quizSettings_.dropTime, 0.5f, 5.0f);
		ImGui::SliderInt("正解のパネルの数", &quizSettings_.answerPanelCount, 1, 3);
		ImGui::SliderFloat("果物が出る時間(秒)", &quizSettings_.fadeTime, 0.0f, 1.0f);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("放電パネル"))
	{
		ImGui::PushID("Discharge");
		ImGui::SliderFloat("予告(秒)", &dischargeSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("放電の時間(秒)", &dischargeSettings_.activeTime, 0.1f, 2.0f);
		ImGui::SliderFloat("安全な高さ(m)", &dischargeSettings_.safeHeight, 0.1f, 1.5f);
		ImGui::SliderFloat("吹き飛ばし", &dischargeSettings_.knockback, 0.0f, 20.0f);
		ImGui::SliderInt("筋の数(1 枚あたり)", &dischargeSettings_.arcCount, 1, 12);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("鉄球"))
	{
		ImGui::PushID("Ball");
		ImGui::SliderFloat("予告(秒)", &ballSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("速さ(m/秒)", &ballSettings_.speed, 2.0f, 20.0f);
		ImGui::SliderFloat("直径(m)", &ballSettings_.diameter, 2.0f, 5.5f);
		ImGui::SliderFloat("吹き飛ばし", &ballSettings_.knockback, 0.0f, 20.0f);
		ImGui::SliderFloat("揺れ", &ballSettings_.shake, 0.0f, 1.0f);
		ImGui::PopID();
	}
	if (ImGui::CollapsingHeader("光の壁"))
	{
		ImGui::PushID("Wall");
		ImGui::SliderFloat("予告(秒)", &wallSettings_.warningTime, 0.3f, 4.0f);
		ImGui::SliderFloat("速さ(m/秒)", &wallSettings_.speed, 1.0f, 15.0f);
		ImGui::SliderFloat("壁の高さ(m)", &wallSettings_.wallHeight, 2.0f, 8.0f);
		ImGui::SliderFloat("厚さ(m)", &wallSettings_.thickness, 0.05f, 1.0f);
		ImGui::SliderFloat("穴の半径(m)", &wallSettings_.holeRadius, 0.6f, 2.5f);
		ImGui::SliderFloat("下の穴の高さ(m)", &wallSettings_.lowHoleHeight, 0.5f, 2.0f);
		ImGui::SliderFloat("上の穴の高さ(m)", &wallSettings_.highHoleHeight, 1.5f, 4.0f);
		ImGui::SliderFloat("はみ出し許容(m)", &wallSettings_.tolerance, 0.0f, 1.0f);
		ImGui::SliderFloat("吹き飛ばし", &wallSettings_.knockback, 0.0f, 20.0f);
		ImGui::PopID();
	}
#endif
}

bool GimmickSpawner::HasParameters() const
{
	return true;
}

void GimmickSpawner::ToJson(nlohmann::json& json) const
{
	json["autoInterval"] = autoInterval_;
	json["weightCount"] = weightCount_;
	json["weight"] = {
		{ "warningTime", weightSettings_.warningTime },
		{ "fallHeight", weightSettings_.fallHeight },
		{ "fallTime", weightSettings_.fallTime },
		{ "stayTime", weightSettings_.stayTime },
		{ "sinkTime", weightSettings_.sinkTime },
		{ "size", weightSettings_.size },
		{ "knockback", weightSettings_.knockback },
		{ "shake", weightSettings_.shake },
	};
	json["laser"] = {
		{ "warningTime", laserSettings_.warningTime },
		{ "speed", laserSettings_.speed },
		{ "lowHeight", laserSettings_.lowHeight },
		{ "highHeight", laserSettings_.highHeight },
		{ "thickness", laserSettings_.thickness },
		{ "knockback", laserSettings_.knockback },
	};
	json["pillar"] = {
		{ "warningTime", pillarSettings_.warningTime },
		{ "speed", pillarSettings_.speed },
		{ "sweepCount", pillarSettings_.sweepCount },
		{ "radius", pillarSettings_.radius },
		{ "height", pillarSettings_.height },
		{ "knockback", pillarSettings_.knockback },
	};
	json["quiz"] = {
		{ "memorizeTime", quizSettings_.memorizeTime },
		{ "answerTime", quizSettings_.answerTime },
		{ "dropTime", quizSettings_.dropTime },
		{ "answerPanelCount", quizSettings_.answerPanelCount },
		{ "fadeTime", quizSettings_.fadeTime },
	};
	json["lightWall"] = {
		{ "warningTime", wallSettings_.warningTime },
		{ "speed", wallSettings_.speed },
		{ "wallHeight", wallSettings_.wallHeight },
		{ "thickness", wallSettings_.thickness },
		{ "holeRadius", wallSettings_.holeRadius },
		{ "lowHoleHeight", wallSettings_.lowHoleHeight },
		{ "highHoleHeight", wallSettings_.highHoleHeight },
		{ "tolerance", wallSettings_.tolerance },
		{ "knockback", wallSettings_.knockback },
	};
	json["discharge"] = {
		{ "warningTime", dischargeSettings_.warningTime },
		{ "activeTime", dischargeSettings_.activeTime },
		{ "safeHeight", dischargeSettings_.safeHeight },
		{ "knockback", dischargeSettings_.knockback },
		{ "arcCount", dischargeSettings_.arcCount },
	};
	json["ball"] = {
		{ "warningTime", ballSettings_.warningTime },
		{ "speed", ballSettings_.speed },
		{ "diameter", ballSettings_.diameter },
		{ "knockback", ballSettings_.knockback },
		{ "shake", ballSettings_.shake },
	};
}

void GimmickSpawner::FromJson(const nlohmann::json& json)
{
	autoInterval_ = json.value("autoInterval", autoInterval_);
	weightCount_ = std::clamp(json.value("weightCount", weightCount_), 1, MAX_WEIGHT_COUNT);
	if (json.contains("weight"))
	{
		const nlohmann::json& weight = json["weight"];
		ReadFloat(weight, "warningTime", weightSettings_.warningTime);
		ReadFloat(weight, "fallHeight", weightSettings_.fallHeight);
		ReadFloat(weight, "fallTime", weightSettings_.fallTime);
		ReadFloat(weight, "stayTime", weightSettings_.stayTime);
		ReadFloat(weight, "sinkTime", weightSettings_.sinkTime);
		ReadFloat(weight, "size", weightSettings_.size);
		ReadFloat(weight, "knockback", weightSettings_.knockback);
		ReadFloat(weight, "shake", weightSettings_.shake);
	}
	if (json.contains("laser"))
	{
		const nlohmann::json& laser = json["laser"];
		ReadFloat(laser, "warningTime", laserSettings_.warningTime);
		ReadFloat(laser, "speed", laserSettings_.speed);
		ReadFloat(laser, "lowHeight", laserSettings_.lowHeight);
		ReadFloat(laser, "highHeight", laserSettings_.highHeight);
		ReadFloat(laser, "thickness", laserSettings_.thickness);
		ReadFloat(laser, "knockback", laserSettings_.knockback);
	}
	if (json.contains("pillar"))
	{
		const nlohmann::json& pillar = json["pillar"];
		ReadFloat(pillar, "warningTime", pillarSettings_.warningTime);
		ReadFloat(pillar, "speed", pillarSettings_.speed);
		pillarSettings_.sweepCount = std::clamp(pillar.value("sweepCount", pillarSettings_.sweepCount), 1, MAX_PILLAR_SWEEP_COUNT);
		ReadFloat(pillar, "radius", pillarSettings_.radius);
		ReadFloat(pillar, "height", pillarSettings_.height);
		ReadFloat(pillar, "knockback", pillarSettings_.knockback);
	}
	if (json.contains("quiz"))
	{
		const nlohmann::json& quiz = json["quiz"];
		ReadFloat(quiz, "memorizeTime", quizSettings_.memorizeTime);
		ReadFloat(quiz, "answerTime", quizSettings_.answerTime);
		ReadFloat(quiz, "dropTime", quizSettings_.dropTime);
		quizSettings_.answerPanelCount = std::clamp(quiz.value("answerPanelCount", quizSettings_.answerPanelCount), 1, 3);
		ReadFloat(quiz, "fadeTime", quizSettings_.fadeTime);
	}
	if (json.contains("lightWall"))
	{
		const nlohmann::json& wall = json["lightWall"];
		ReadFloat(wall, "warningTime", wallSettings_.warningTime);
		ReadFloat(wall, "speed", wallSettings_.speed);
		ReadFloat(wall, "wallHeight", wallSettings_.wallHeight);
		ReadFloat(wall, "thickness", wallSettings_.thickness);
		ReadFloat(wall, "holeRadius", wallSettings_.holeRadius);
		ReadFloat(wall, "lowHoleHeight", wallSettings_.lowHoleHeight);
		ReadFloat(wall, "highHoleHeight", wallSettings_.highHoleHeight);
		ReadFloat(wall, "tolerance", wallSettings_.tolerance);
		ReadFloat(wall, "knockback", wallSettings_.knockback);
	}
	if (json.contains("discharge"))
	{
		const nlohmann::json& discharge = json["discharge"];
		ReadFloat(discharge, "warningTime", dischargeSettings_.warningTime);
		ReadFloat(discharge, "activeTime", dischargeSettings_.activeTime);
		ReadFloat(discharge, "safeHeight", dischargeSettings_.safeHeight);
		ReadFloat(discharge, "knockback", dischargeSettings_.knockback);
		dischargeSettings_.arcCount = std::clamp(discharge.value("arcCount", dischargeSettings_.arcCount), 1, 12);
	}
	if (json.contains("ball"))
	{
		const nlohmann::json& ball = json["ball"];
		ReadFloat(ball, "warningTime", ballSettings_.warningTime);
		ReadFloat(ball, "speed", ballSettings_.speed);
		ReadFloat(ball, "diameter", ballSettings_.diameter);
		ReadFloat(ball, "knockback", ballSettings_.knockback);
		ReadFloat(ball, "shake", ballSettings_.shake);
	}
}

float GimmickSpawner::GetLaneSide(int lane)
{
	return LANES[std::clamp(lane, 0, LANE_COUNT - 1)];
}

void GimmickSpawner::SpawnWeights(int count, const SpawnOptions& options)
{
	WeightSettings settings = weightSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	settings.fallTime /= SafeScale(options.speedScale);
	for (int index : FilterSafePanels(PickPanels(count)))
	{
		CreateGimmickObject("Weight")->AddComponent<FallingWeight>(context_, settings, index);
	}
}

void GimmickSpawner::SpawnLaser(SWEEP_DIRECTION direction, LASER_HEIGHT height, const SpawnOptions& options)
{
	LaserSettings settings = laserSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	settings.speed *= SafeScale(options.speedScale);
	CreateGimmickObject("Laser")->AddComponent<SweepLaser>(context_, settings, direction, height);
}

void GimmickSpawner::SpawnPillar(SWEEP_DIRECTION direction, PILLAR_SIDE enterSide, const SpawnOptions& options)
{
	PillarSettings settings = pillarSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	settings.speed *= SafeScale(options.speedScale);
	CreateGimmickObject("Laser Pillar")->AddComponent<LaserPillar>(context_, settings, direction, enterSide);
}

void GimmickSpawner::SpawnLightWall(SWEEP_DIRECTION direction, float holeSide, HOLE_HEIGHT holeHeight, const SpawnOptions& options)
{
	LightWallSettings settings = wallSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	settings.speed *= SafeScale(options.speedScale);
	CreateGimmickObject("Light Wall")->AddComponent<LightWall>(context_, settings, direction, holeSide, holeHeight);
}

void GimmickSpawner::SpawnQuiz(int answerCount, bool isShuffle, const SpawnOptions& options)
{
	QuizSettings settings = quizSettings_;
	settings.memorizeTime *= SafeScale(options.warningScale);
	settings.answerTime /= SafeScale(options.speedScale);
	if (answerCount > 0)
	{
		settings.answerPanelCount = std::clamp(answerCount, 1, 3);
	}
	FRUIT answer = FRUIT::APPLE;
	const FruitQuiz::Layout layout = FruitQuiz::MakeLayout(random_, settings.answerPanelCount, answer);
	quiz_ = CreateGimmickObject("Fruit Quiz");
	FruitQuiz* quiz = quiz_->AddComponent<FruitQuiz>(context_, settings, layout, answer);
	quiz->SetShuffle(isShuffle);
}

void GimmickSpawner::SpawnDischarge(DISCHARGE_PATTERN pattern, int count, const SpawnOptions& options)
{
	const std::vector<int> indices = FilterSafePanels(DischargePanel::MakePattern(pattern, count, random_));
	if (indices.empty())
	{
		return;
	}
	DischargeSettings settings = dischargeSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	CreateGimmickObject("Discharge")->AddComponent<DischargePanel>(context_, settings, indices);
}

void GimmickSpawner::SpawnBall(SWEEP_DIRECTION direction, float laneSide, const SpawnOptions& options)
{
	BallSettings settings = ballSettings_;
	settings.warningTime *= SafeScale(options.warningScale);
	settings.speed *= SafeScale(options.speedScale);
	CreateGimmickObject("Rolling Ball")->AddComponent<RollingBall>(context_, settings, direction, laneSide);
}
bool GimmickSpawner::IsQuizRunning() const
{
	return quiz_ != nullptr;
}

bool GimmickSpawner::HasActiveGimmicks() const
{
	for (GameObject* gimmick : activeGimmicks_)
	{
		if (!gimmick->IsDestroyed())
		{
			return true;
		}
	}
	return false;
}

void GimmickSpawner::SetAutoRunning(bool isRunning)
{
	isAutoRunning_ = isRunning;
	// 始めてすぐ出すと開始の合図と重なるので、1 回分待ってから出す
	autoTimer_ = autoInterval_;
}

void GimmickSpawner::ClearAll()
{
	RemoveFinished();
	Scene* scene = GetGameObject()->GetScene();
	for (GameObject* gimmick : activeGimmicks_)
	{
		// 床やテレビを変えたギミックは、消す前に元に戻させる
		if (Gimmick* component = gimmick->GetComponent<Gimmick>())
		{
			component->Cancel();
		}
		scene->Destroy(gimmick);
	}
	activeGimmicks_.clear();
	quiz_ = nullptr;
}

GameObject* GimmickSpawner::CreateGimmickObject(const char* name)
{
	GameObject* gimmick = GetGameObject()->GetScene()->CreateGameObject(name);
	activeGimmicks_.push_back(gimmick);
	return gimmick;
}

void GimmickSpawner::SpawnDemoStep()
{
	switch (static_cast<DEMO_STEP>(demoStep_))
	{
	case DEMO_STEP::WEIGHTS:
		SpawnWeights(weightCount_);
		break;
	case DEMO_STEP::LOW_LASER:
		SpawnLaser(PickDirection(), LASER_HEIGHT::LOW);
		break;
	case DEMO_STEP::HIGH_LASER:
		SpawnLaser(PickDirection(), LASER_HEIGHT::HIGH);
		break;
	case DEMO_STEP::PILLAR:
		SpawnPillar(PickDirection(), PickPillarSide());
		break;
	case DEMO_STEP::LOW_HOLE_WALL:
		SpawnLightWall(PickDirection(), PickLane(), HOLE_HEIGHT::LOW);
		break;
	case DEMO_STEP::HIGH_HOLE_WALL:
		SpawnLightWall(PickDirection(), PickLane(), HOLE_HEIGHT::HIGH);
		break;
	case DEMO_STEP::WEIGHTS_AND_LASER:
		SpawnWeights(weightCount_);
		SpawnLaser(PickDirection(), LASER_HEIGHT::LOW);
		break;
	case DEMO_STEP::TWO_PILLARS:
	{
		// 2 本の柱は同じ列を、左右から対称に横切らせる（どの瞬間も、危ないのは 1 列だけにする）
		const SWEEP_DIRECTION direction = PickDirection();
		SpawnPillar(direction, PILLAR_SIDE::LEFT);
		SpawnPillar(direction, PILLAR_SIDE::RIGHT);
		break;
	}
	case DEMO_STEP::QUIZ:
		SpawnQuiz();
		break;
	case DEMO_STEP::DISCHARGE:
		SpawnDischarge(DISCHARGE_PATTERN::RANDOM, weightCount_);
		break;
	case DEMO_STEP::BALL:
		SpawnBall(PickDirection(), PickLane());
		break;
	case DEMO_STEP::COUNT:
		break;
	}
	demoStep_ = (demoStep_ + 1) % static_cast<int>(DEMO_STEP::COUNT);
}

std::vector<int> GimmickSpawner::FilterSafePanels(const std::vector<int>& wanted)
{
	std::vector<int> result;
	for (int index : wanted)
	{
		if (index >= 0 && index < PanelGrid::PANEL_COUNT && !IsPanelBusy(index) && std::find(result.begin(), result.end(), index) == result.end())
		{
			result.push_back(index);
		}
	}
	// 安全なパネル（使われていない・落ちていない・今回も使わない）が 1 枚も残らないなら、残るまで減らす
	auto countSafe = [this, &result]()
	{
		int safe = 0;
		for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
		{
			if (!IsPanelBusy(i) && std::find(result.begin(), result.end(), i) == result.end())
			{
				++safe;
			}
		}
		return safe;
	};
	while (!result.empty() && countSafe() < 1)
	{
		result.pop_back();
	}
	return result;
}

bool GimmickSpawner::IsPanelBusy(int panelIndex) const
{
	if (context_.grid != nullptr && !context_.grid->GetPanel(panelIndex)->IsSolid())
	{
		return true;
	}
	for (GameObject* gimmick : activeGimmicks_)
	{
		if (gimmick->IsDestroyed())
		{
			continue;
		}
		const Gimmick* component = gimmick->GetComponent<Gimmick>();
		if (component != nullptr && component->UsesPanel(panelIndex))
		{
			return true;
		}
	}
	return false;
}

std::vector<int> GimmickSpawner::PickPanels(int count)
{
	std::vector<int> indices(PanelGrid::PANEL_COUNT);
	for (int i = 0; i < PanelGrid::PANEL_COUNT; ++i)
	{
		indices[i] = i;
	}
	std::shuffle(indices.begin(), indices.end(), random_);
	indices.resize(static_cast<size_t>(std::clamp(count, 0, MAX_WEIGHT_COUNT)));
	return indices;
}

SWEEP_DIRECTION GimmickSpawner::PickDirection()
{
	std::uniform_int_distribution<int> distribution(0, static_cast<int>(SWEEP_DIRECTION::COUNT) - 1);
	return static_cast<SWEEP_DIRECTION>(distribution(random_));
}

float GimmickSpawner::PickLane()
{
	std::uniform_int_distribution<int> distribution(0, LANE_COUNT - 1);
	return LANES[distribution(random_)];
}

PILLAR_SIDE GimmickSpawner::PickPillarSide()
{
	std::uniform_int_distribution<int> distribution(0, static_cast<int>(PILLAR_SIDE::COUNT) - 1);
	return static_cast<PILLAR_SIDE>(distribution(random_));
}

void GimmickSpawner::RemoveFinished()
{
	// ギミックは終わると自分で消えるので、消えたものを一覧から外す
	Scene* scene = GetGameObject()->GetScene();
	activeGimmicks_.erase(std::remove_if(activeGimmicks_.begin(), activeGimmicks_.end(), [scene](GameObject* gimmick)
	{
		return !scene->Contains(gimmick) || gimmick->IsDestroyed();
	}), activeGimmicks_.end());
	if (quiz_ != nullptr && std::find(activeGimmicks_.begin(), activeGimmicks_.end(), quiz_) == activeGimmicks_.end())
	{
		quiz_ = nullptr;
	}
}
