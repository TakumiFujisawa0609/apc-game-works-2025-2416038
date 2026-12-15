#include "Game/Director/GameDirector.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include "Engine/Debug/Debug.h"
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Time.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Game/Flow/GameFlow.h"
#include "Game/Gimmick/GimmickSpawner.h"
#include "Game/Player/PlayerHealth.h"
#include "Game/Stage/StudioLights.h"
#include "Game/Stage/TvScreen.h"
#include "Game/UI/GameHud.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// 予告カードの画像
	constexpr const char* WEIGHT_CARD = "Resource/Texture/WeightAnnounce.png";
	constexpr const char* LASER_CARD = "Resource/Texture/LaserAnnounce.png";
	constexpr const char* PILLAR_CARD = "Resource/Texture/Announce/Pillar.png";
	constexpr const char* LIGHT_WALL_CARD = "Resource/Texture/Announce/LightWall.png";
	constexpr const char* DISCHARGE_CARD = "Resource/Texture/Announce/Discharge.png";
	constexpr const char* BALL_CARD = "Resource/Texture/Announce/Ball.png";
	constexpr const char* BLACKOUT_CARD = "Resource/Texture/Announce/Blackout.png";
	constexpr const char* COMMERCIAL_CARD = "Resource/Texture/Announce/Commercial.png";
	constexpr const char* START_CARD = "Resource/Texture/Announce/Start.png";
	constexpr const char* LAST_30_CARD = "Resource/Texture/Announce/Last30.png";
	constexpr const char* CLEAR_CARD = "Resource/Texture/Announce/Clear.png";

	const char* const ALL_CARDS[] = { WEIGHT_CARD, LASER_CARD, PILLAR_CARD, LIGHT_WALL_CARD, DISCHARGE_CARD, BALL_CARD, BLACKOUT_CARD, COMMERCIAL_CARD, START_CARD, LAST_30_CARD, CLEAR_CARD };

	// 画面の真ん中に出す文字の色
	const Color COMMERCIAL_COLOR = Color(0.55f, 0.9f, 1.0f);
	const Color BLACKOUT_COLOR = Color(1.0f, 0.85f, 0.3f);

	// 画面の真ん中に出す文字の時間（秒）
	constexpr float MESSAGE_TIME = 1.2f;

	// ゲームオーバーのとき、テレビに乗せる砂嵐の強さ（放送事故）
	constexpr float GAME_OVER_STATIC = 0.9f;

	// 列・向き・高さの数
	constexpr int LANE_COUNT = 3;
	constexpr int HEIGHT_COUNT = 2;
}

const char* GameDirector::GetCardPath(TIMELINE_EVENT_TYPE type, TV_CARD card)
{
	switch (type)
	{
	case TIMELINE_EVENT_TYPE::WEIGHTS:
		return WEIGHT_CARD;
	case TIMELINE_EVENT_TYPE::LASER:
		return LASER_CARD;
	case TIMELINE_EVENT_TYPE::PILLAR:
		return PILLAR_CARD;
	case TIMELINE_EVENT_TYPE::LIGHT_WALL:
		return LIGHT_WALL_CARD;
	case TIMELINE_EVENT_TYPE::DISCHARGE:
		return DISCHARGE_CARD;
	case TIMELINE_EVENT_TYPE::BALL:
		return BALL_CARD;
	case TIMELINE_EVENT_TYPE::BLACKOUT:
		return BLACKOUT_CARD;
	case TIMELINE_EVENT_TYPE::COMMERCIAL:
		return COMMERCIAL_CARD;
	case TIMELINE_EVENT_TYPE::TV_CARD:
		switch (card)
		{
		case TV_CARD::START:
			return START_CARD;
		case TV_CARD::LAST_30:
			return LAST_30_CARD;
		case TV_CARD::CLEAR:
			return CLEAR_CARD;
		case TV_CARD::COUNT:
			break;
		}
		return nullptr;
	case TIMELINE_EVENT_TYPE::QUIZ:
	case TIMELINE_EVENT_TYPE::COUNT:
		break;
	}
	return nullptr;
}

void GameDirector::Preload()
{
	for (const char* path : ALL_CARDS)
	{
		Resources::PreloadTexture(path);
	}
}

GameDirector::GameDirector(const GameDirectorContext& context)
	: context_(context)
	, random_(std::random_device{}())
{
}

const char* GameDirector::GetTypeName() const
{
	return "GameDirector";
}

void GameDirector::Awake()
{
	LoadTimeline();
}

void GameDirector::Update()
{
	if (context_.flow == nullptr)
	{
		return;
	}
	const bool isPlaying = context_.flow->IsPlaying();
	if (wasPlaying_ && !isPlaying)
	{
		OnFinished();
	}
	wasPlaying_ = isPlaying;
	if (!isPlaying)
	{
		return;
	}

	const float deltaTime = Time::GetDeltaTime();
	const float time = context_.flow->GetElapsedTime();
	// 経過時間が飛んだ（ImGui で進めた・戻した）なら、その時間から出し直す
	if (time < lastTime_ - 0.001f || time > lastTime_ + JUMP_THRESHOLD)
	{
		Seek(time);
	}
	lastTime_ = time;

	UpdateCommercial(deltaTime);

	if (cardTimer_ > 0.0f)
	{
		cardTimer_ -= deltaTime;
		// クイズの間は、テレビをクイズに任せる
		if (cardTimer_ <= 0.0f && context_.tv != nullptr && commercialTimer_ <= 0.0f && (context_.gimmicks == nullptr || !context_.gimmicks->IsQuizRunning()))
		{
			context_.tv->ShowIdle();
		}
	}

	if (!isEnabled_)
	{
		return;
	}
	while (nextIndex_ < events_.size() && events_[nextIndex_].time <= time)
	{
		const TimelineEvent& next = events_[nextIndex_];
		if (context_.gimmicks != nullptr && next.IsGimmick())
		{
			// クイズの間はほかのギミックを出さない。クイズは、ほかのギミックが終わってから始める
			// （床が落ちるのと重なると避けようがない。待った分だけ、後ろへずれる）
			if (context_.gimmicks->IsQuizRunning())
			{
				break;
			}
			if (next.type == TIMELINE_EVENT_TYPE::QUIZ && context_.gimmicks->HasActiveGimmicks())
			{
				break;
			}
		}
		Fire(next);
		++nextIndex_;
	}
}

void GameDirector::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	const float time = context_.flow != nullptr ? context_.flow->GetElapsedTime() : 0.0f;
	ImGui::Text("経過: %.1f 秒　次: %d / %d", time, static_cast<int>(nextIndex_), static_cast<int>(events_.size()));
	ImGui::Checkbox("進行表に沿って出す", &isEnabled_);
	if (ImGui::Checkbox("無敵", &isGodMode_) && context_.health != nullptr)
	{
		context_.health->SetGodMode(isGodMode_);
	}
	if (ImGui::SliderFloat("時間の速さ", &timeScale_, 0.1f, 3.0f))
	{
		Time::SetTimeScale(timeScale_);
	}
	ImGui::SetNextItemWidth(120.0f);
	ImGui::InputFloat("##SeekTime", &seekTime_, 1.0f, 10.0f, "%.1f");
	ImGui::SameLine();
	if (ImGui::Button("この時間へ飛ぶ") && context_.flow != nullptr && context_.flow->IsPlaying())
	{
		context_.flow->SetElapsedTime(seekTime_);
	}

	if (ImGui::Button("読み込む"))
	{
		LoadTimeline();
		Seek(time);
	}
	ImGui::SameLine();
	if (ImGui::Button("保存する"))
	{
		SortEvents();
		SaveTimeline();
	}
	ImGui::SameLine();
	if (ImGui::Button("時間順に並べる"))
	{
		SortEvents();
		Seek(time);
	}
	ImGui::SameLine();
	if (ImGui::Button("今の時間に追加"))
	{
		TimelineEvent added;
		added.time = time;
		events_.push_back(added);
		selectedIndex_ = static_cast<int>(events_.size()) - 1;
	}

	// 一覧（色：灰色 = 出した、白 = これから）
	if (ImGui::BeginChild("Timeline", ImVec2(0.0f, 260.0f), true))
	{
		for (int i = 0; i < static_cast<int>(events_.size()); ++i)
		{
			const TimelineEvent& item = events_[i];
			ImGui::PushID(i);
			const bool isDone = static_cast<size_t>(i) < nextIndex_;
			if (isDone)
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.55f, 1.0f));
			}
			char label[160] = {};
			std::snprintf(label, sizeof(label), "%6.1f  %s  %s", item.time, TimelineEvent::GetTypeName(item.type), item.Describe().c_str());
			if (ImGui::Selectable(label, selectedIndex_ == i))
			{
				selectedIndex_ = i;
			}
			if (isDone)
			{
				ImGui::PopStyleColor();
			}
			ImGui::PopID();
		}
	}
	ImGui::EndChild();

	if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(events_.size()))
	{
		TimelineEvent& selected = events_[selectedIndex_];
		if (ImGui::Button("今すぐ出す"))
		{
			Fire(selected);
		}
		ImGui::SameLine();
		if (ImGui::Button("この時間へ飛ぶ##Event") && context_.flow != nullptr && context_.flow->IsPlaying())
		{
			// 少し前へ飛ぶ（予告から見られるように）
			context_.flow->SetElapsedTime(Mathf::Max(selected.time - 0.5f, 0.0f));
		}
		ImGui::SameLine();
		if (ImGui::Button("消す"))
		{
			events_.erase(events_.begin() + selectedIndex_);
			selectedIndex_ = -1;
			Seek(time);
		}
		else
		{
			DrawEventEditor(selected);
		}
	}
#endif
}

bool GameDirector::LoadTimeline()
{
	std::ifstream file(TIMELINE_PATH);
	if (!file)
	{
		Debug::LogWarning(std::string("進行表が読めません: ") + TIMELINE_PATH);
		return false;
	}
	const nlohmann::json json = nlohmann::json::parse(file, nullptr, false);
	if (json.is_discarded() || !json.contains("events") || !json["events"].is_array())
	{
		Debug::LogWarning(std::string("進行表の書き方が違います: ") + TIMELINE_PATH);
		return false;
	}
	events_.clear();
	for (const nlohmann::json& item : json["events"])
	{
		TimelineEvent loaded;
		loaded.FromJson(item);
		events_.push_back(loaded);
	}
	SortEvents();
	nextIndex_ = 0;
	selectedIndex_ = -1;
	return true;
}

bool GameDirector::SaveTimeline() const
{
	nlohmann::json events = nlohmann::json::array();
	for (const TimelineEvent& item : events_)
	{
		nlohmann::json json;
		item.ToJson(json);
		events.push_back(json);
	}
	std::ofstream file(TIMELINE_PATH);
	if (!file)
	{
		Debug::LogWarning(std::string("進行表を保存できません: ") + TIMELINE_PATH);
		return false;
	}
	nlohmann::json root;
	root["events"] = events;
	file << root.dump(1, '\t');
	Debug::Log(std::string("進行表を保存しました: ") + TIMELINE_PATH);
	return true;
}

void GameDirector::Fire(const TimelineEvent& timelineEvent)
{
	SpawnOptions options;
	options.warningScale = timelineEvent.warningScale;
	options.speedScale = timelineEvent.speedScale;
	const SWEEP_DIRECTION direction = static_cast<SWEEP_DIRECTION>(PickIfRandom(timelineEvent.direction, static_cast<int>(SWEEP_DIRECTION::COUNT)));
	GimmickSpawner* gimmicks = context_.gimmicks;

	switch (timelineEvent.type)
	{
	case TIMELINE_EVENT_TYPE::WEIGHTS:
		if (gimmicks != nullptr)
		{
			gimmicks->SpawnWeights(timelineEvent.count, options);
		}
		break;
	case TIMELINE_EVENT_TYPE::LASER:
		if (gimmicks != nullptr)
		{
			gimmicks->SpawnLaser(direction, static_cast<LASER_HEIGHT>(PickIfRandom(timelineEvent.height, HEIGHT_COUNT)), options);
		}
		break;
	case TIMELINE_EVENT_TYPE::PILLAR:
		if (gimmicks != nullptr)
		{
			const float startSide = GimmickSpawner::GetLaneSide(PickIfRandom(timelineEvent.lane, LANE_COUNT));
			const float endSide = GimmickSpawner::GetLaneSide(PickIfRandom(timelineEvent.endLane, LANE_COUNT));
			gimmicks->SpawnPillar(direction, startSide, endSide, options);
		}
		break;
	case TIMELINE_EVENT_TYPE::LIGHT_WALL:
		if (gimmicks != nullptr)
		{
			const float holeSide = GimmickSpawner::GetLaneSide(PickIfRandom(timelineEvent.lane, LANE_COUNT));
			gimmicks->SpawnLightWall(direction, holeSide, static_cast<HOLE_HEIGHT>(PickIfRandom(timelineEvent.height, HEIGHT_COUNT)), options);
		}
		break;
	case TIMELINE_EVENT_TYPE::QUIZ:
		if (gimmicks != nullptr && !gimmicks->IsQuizRunning())
		{
			// クイズはテレビを使うので、カードは映さない
			cardTimer_ = 0.0f;
			gimmicks->SpawnQuiz(timelineEvent.answerCount, timelineEvent.isShuffle, options);
		}
		break;
	case TIMELINE_EVENT_TYPE::DISCHARGE:
		if (gimmicks != nullptr)
		{
			gimmicks->SpawnDischarge(static_cast<DISCHARGE_PATTERN>(std::clamp(timelineEvent.pattern, 0, static_cast<int>(DISCHARGE_PATTERN::COUNT) - 1)), timelineEvent.count, options);
		}
		break;
	case TIMELINE_EVENT_TYPE::BALL:
		if (gimmicks != nullptr)
		{
			gimmicks->SpawnBall(direction, GimmickSpawner::GetLaneSide(PickIfRandom(timelineEvent.lane, LANE_COUNT)), options);
		}
		break;
	case TIMELINE_EVENT_TYPE::BLACKOUT:
		if (context_.lights != nullptr)
		{
			context_.lights->StartBlackout(timelineEvent.duration);
		}
		if (context_.hud != nullptr)
		{
			context_.hud->ShowMessage("BLACKOUT!", BLACKOUT_COLOR, MESSAGE_TIME, "停電！ 光るパネルをよく見て");
		}
		break;
	case TIMELINE_EVENT_TYPE::COMMERCIAL:
		commercialTime_ = Mathf::Max(timelineEvent.duration, 0.1f);
		commercialTimer_ = commercialTime_;
		if (context_.hud != nullptr)
		{
			context_.hud->ShowMessage("CM", COMMERCIAL_COLOR, MESSAGE_TIME, "ひと休み。CM のあいだは何も来ない");
		}
		break;
	case TIMELINE_EVENT_TYPE::TV_CARD:
	case TIMELINE_EVENT_TYPE::COUNT:
		break;
	}

	// テレビに予告カードを映す（CM は CM が終わるまで映す）
	const char* card = GetCardPath(timelineEvent.type, timelineEvent.card);
	if (card != nullptr)
	{
		float duration = CARD_TIME;
		if (timelineEvent.type == TIMELINE_EVENT_TYPE::TV_CARD)
		{
			duration = timelineEvent.duration;
		}
		else if (timelineEvent.type == TIMELINE_EVENT_TYPE::COMMERCIAL)
		{
			duration = commercialTime_;
		}
		ShowCard(card, duration);
	}
}

void GameDirector::Seek(float time)
{
	if (context_.gimmicks != nullptr)
	{
		context_.gimmicks->ClearAll();
	}
	if (context_.lights != nullptr)
	{
		context_.lights->Restore();
	}
	commercialTimer_ = 0.0f;
	cardTimer_ = 0.0f;
	if (context_.tv != nullptr)
	{
		context_.tv->HideTimer();
		context_.tv->SetStatic(0.0f);
		context_.tv->ShowIdle();
	}
	// 飛んだ先の時間より前のイベントは、出したことにする
	nextIndex_ = 0;
	while (nextIndex_ < events_.size() && events_[nextIndex_].time < time)
	{
		++nextIndex_;
	}
	lastTime_ = time;
}

void GameDirector::OnFinished()
{
	if (context_.lights != nullptr)
	{
		context_.lights->Restore();
	}
	commercialTimer_ = 0.0f;
	cardTimer_ = 0.0f;
	if (context_.tv == nullptr || context_.flow == nullptr)
	{
		return;
	}
	context_.tv->HideTimer();
	if (context_.flow->GetState() == GAME_STATE::CLEAR)
	{
		context_.tv->SetStatic(0.0f);
		context_.tv->ShowImage(Resources::LoadTexture(CLEAR_CARD));
	}
	else
	{
		// 放送事故
		context_.tv->SetStatic(GAME_OVER_STATIC);
	}
}

void GameDirector::ShowCard(const char* path, float duration)
{
	if (context_.tv == nullptr || (context_.gimmicks != nullptr && context_.gimmicks->IsQuizRunning()))
	{
		return;
	}
	context_.tv->ShowImage(Resources::LoadTexture(path));
	cardTimer_ = duration;
}

void GameDirector::UpdateCommercial(float deltaTime)
{
	if (commercialTimer_ <= 0.0f)
	{
		return;
	}
	commercialTimer_ -= deltaTime;
	if (context_.tv == nullptr)
	{
		return;
	}
	if (commercialTimer_ > 0.0f)
	{
		context_.tv->SetTimer(commercialTimer_ / commercialTime_);
	}
	else
	{
		context_.tv->HideTimer();
	}
}

void GameDirector::SortEvents()
{
	// 同じ時間のものは、書いた順を保つ（stable_sort）
	std::stable_sort(events_.begin(), events_.end(), [](const TimelineEvent& a, const TimelineEvent& b)
	{
		return a.time < b.time;
	});
	selectedIndex_ = -1;
}

int GameDirector::PickIfRandom(int value, int count)
{
	if (value >= 0 && value < count)
	{
		return value;
	}
	std::uniform_int_distribution<int> distribution(0, count - 1);
	return distribution(random_);
}

void GameDirector::DrawEventEditor(TimelineEvent& timelineEvent)
{
#ifdef USE_DEBUG_TOOLS
	const char* typeNames[static_cast<int>(TIMELINE_EVENT_TYPE::COUNT)] = {};
	for (int i = 0; i < static_cast<int>(TIMELINE_EVENT_TYPE::COUNT); ++i)
	{
		typeNames[i] = TimelineEvent::GetTypeName(static_cast<TIMELINE_EVENT_TYPE>(i));
	}
	// 「ばらばら」を先頭に置いた一覧（値は -1 から）
	const char* directionNames[] = { "ばらばら", "左 → 右", "右 → 左", "手前 → 奥", "奥 → 手前" };
	const char* heightNames[] = { "ばらばら", "低い / 下", "高い / 上" };
	const char* laneNames[] = { "ばらばら", "左の列", "真ん中の列", "右の列" };
	const char* patternNames[] = { "ばらばら", "横 1 列", "縦 1 列", "十字", "市松", "外周" };
	const char* cardNames[] = { "START", "LAST 30", "CLEAR" };

	ImGui::Separator();
	ImGui::DragFloat("時間(秒)", &timelineEvent.time, 0.1f, 0.0f, 600.0f, "%.1f");
	int type = static_cast<int>(timelineEvent.type);
	if (ImGui::Combo("種類", &type, typeNames, static_cast<int>(TIMELINE_EVENT_TYPE::COUNT)))
	{
		timelineEvent.type = static_cast<TIMELINE_EVENT_TYPE>(type);
	}

	// 「ばらばら（-1）」を含む値は、+1 してコンボの番号にする
	auto comboWithRandom = [](const char* label, int& value, const char* const* names, int count)
	{
		int index = value + 1;
		if (ImGui::Combo(label, &index, names, count + 1))
		{
			value = index - 1;
		}
	};

	switch (timelineEvent.type)
	{
	case TIMELINE_EVENT_TYPE::WEIGHTS:
		ImGui::SliderInt("数", &timelineEvent.count, 1, 8);
		break;
	case TIMELINE_EVENT_TYPE::LASER:
		comboWithRandom("向き", timelineEvent.direction, directionNames, 4);
		comboWithRandom("高さ", timelineEvent.height, heightNames, 2);
		break;
	case TIMELINE_EVENT_TYPE::PILLAR:
		comboWithRandom("向き", timelineEvent.direction, directionNames, 4);
		comboWithRandom("出る列", timelineEvent.lane, laneNames, 3);
		comboWithRandom("抜ける列", timelineEvent.endLane, laneNames, 3);
		break;
	case TIMELINE_EVENT_TYPE::LIGHT_WALL:
		comboWithRandom("向き", timelineEvent.direction, directionNames, 4);
		comboWithRandom("穴の列", timelineEvent.lane, laneNames, 3);
		comboWithRandom("穴の高さ", timelineEvent.height, heightNames, 2);
		break;
	case TIMELINE_EVENT_TYPE::QUIZ:
		ImGui::SliderInt("正解の数", &timelineEvent.answerCount, 1, 3);
		ImGui::Checkbox("途中で入れ替える", &timelineEvent.isShuffle);
		break;
	case TIMELINE_EVENT_TYPE::DISCHARGE:
		ImGui::Combo("並べ方", &timelineEvent.pattern, patternNames, static_cast<int>(DISCHARGE_PATTERN::COUNT));
		ImGui::SliderInt("枚数(ばらばら)", &timelineEvent.count, 1, 8);
		break;
	case TIMELINE_EVENT_TYPE::BALL:
		comboWithRandom("向き", timelineEvent.direction, directionNames, 4);
		comboWithRandom("列", timelineEvent.lane, laneNames, 3);
		break;
	case TIMELINE_EVENT_TYPE::BLACKOUT:
	case TIMELINE_EVENT_TYPE::COMMERCIAL:
		ImGui::SliderFloat("長さ(秒)", &timelineEvent.duration, 1.0f, 40.0f);
		break;
	case TIMELINE_EVENT_TYPE::TV_CARD:
	{
		int card = static_cast<int>(timelineEvent.card);
		if (ImGui::Combo("カード", &card, cardNames, static_cast<int>(TV_CARD::COUNT)))
		{
			timelineEvent.card = static_cast<TV_CARD>(card);
		}
		ImGui::SliderFloat("長さ(秒)", &timelineEvent.duration, 0.5f, 10.0f);
		break;
	}
	case TIMELINE_EVENT_TYPE::COUNT:
		break;
	}
	if (timelineEvent.IsGimmick())
	{
		ImGui::SliderFloat("予告の倍率", &timelineEvent.warningScale, 0.3f, 2.0f);
		ImGui::SliderFloat("速さの倍率", &timelineEvent.speedScale, 0.3f, 2.0f);
	}
#else
	(void)timelineEvent;
#endif
}
