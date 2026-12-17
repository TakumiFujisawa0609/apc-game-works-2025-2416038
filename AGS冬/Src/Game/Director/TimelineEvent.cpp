#include "Game/Director/TimelineEvent.h"

#include <algorithm>
#include <cstdio>
#include <nlohmann/json.hpp>

namespace
{
	// 種類の表示名と JSON での名前（TIMELINE_EVENT_TYPE の順）
	const char* const TYPE_NAMES[] = { "重り", "横レーザー", "縦レーザー", "光の壁", "クイズ", "放電パネル", "鉄球", "停電", "CM", "テレビのカード" };
	const char* const TYPE_KEYS[] = { "weights", "laser", "pillar", "lightWall", "quiz", "discharge", "ball", "blackout", "commercial", "tvCard" };

	// 向き・高さ・入ってくる側・放電の並べ方・カードの JSON での名前
	const char* const DIRECTION_KEYS[] = { "+x", "-x", "+z", "-z" };
	const char* const HEIGHT_KEYS[] = { "low", "high" };
	const char* const SIDE_KEYS[] = { "left", "right" };
	const char* const PATTERN_KEYS[] = { "random", "row", "column", "cross", "checker", "ring" };
	const char* const CARD_KEYS[] = { "start", "last30", "clear" };

	constexpr const char* RANDOM_KEY = "random";

	/// <summary>
	/// 名前の一覧から番号を探す
	/// </summary>
	/// <param name="keys">名前の一覧</param>
	/// <param name="count">一覧の数</param>
	/// <param name="key">探す名前</param>
	/// <param name="fallback">見つからないときの番号</param>
	/// <returns>番号</returns>
	int FindKey(const char* const* keys, int count, const std::string& key, int fallback)
	{
		for (int i = 0; i < count; ++i)
		{
			if (key == keys[i])
			{
				return i;
			}
		}
		return fallback;
	}

	/// <summary>
	/// 「ばらばら（-1）」も表せる番号を、JSON の名前にする
	/// </summary>
	/// <param name="keys">名前の一覧</param>
	/// <param name="count">一覧の数</param>
	/// <param name="value">番号（-1 でばらばら）</param>
	/// <returns>名前</returns>
	const char* ToKeyOrRandom(const char* const* keys, int count, int value)
	{
		return value >= 0 && value < count ? keys[value] : RANDOM_KEY;
	}

	/// <summary>
	/// JSON の名前を、「ばらばら（-1）」も表せる番号にする
	/// </summary>
	/// <param name="json">JSON</param>
	/// <param name="name">値の名前</param>
	/// <param name="keys">名前の一覧</param>
	/// <param name="count">一覧の数</param>
	/// <param name="value">読み込む先（無ければそのまま）</param>
	void ReadKeyOrRandom(const nlohmann::json& json, const char* name, const char* const* keys, int count, int& value)
	{
		if (!json.contains(name))
		{
			return;
		}
		const nlohmann::json& item = json[name];
		if (item.is_number_integer())
		{
			value = std::clamp(item.get<int>(), -1, count - 1);
			return;
		}
		if (item.is_string())
		{
			value = FindKey(keys, count, item.get<std::string>(), -1);
		}
	}
}

void TimelineEvent::ToJson(nlohmann::json& json) const
{
	json["time"] = time;
	json["type"] = GetTypeKey(type);
	switch (type)
	{
	case TIMELINE_EVENT_TYPE::WEIGHTS:
		json["count"] = count;
		break;
	case TIMELINE_EVENT_TYPE::LASER:
		json["direction"] = ToKeyOrRandom(DIRECTION_KEYS, 4, direction);
		json["height"] = ToKeyOrRandom(HEIGHT_KEYS, 2, height);
		break;
	case TIMELINE_EVENT_TYPE::PILLAR:
		json["direction"] = ToKeyOrRandom(DIRECTION_KEYS, 4, direction);
		json["side"] = ToKeyOrRandom(SIDE_KEYS, 2, side);
		break;
	case TIMELINE_EVENT_TYPE::LIGHT_WALL:
		json["direction"] = ToKeyOrRandom(DIRECTION_KEYS, 4, direction);
		json["lane"] = lane;
		json["height"] = ToKeyOrRandom(HEIGHT_KEYS, 2, height);
		break;
	case TIMELINE_EVENT_TYPE::QUIZ:
		json["answerCount"] = answerCount;
		json["shuffle"] = isShuffle;
		break;
	case TIMELINE_EVENT_TYPE::DISCHARGE:
		json["pattern"] = PATTERN_KEYS[std::clamp(pattern, 0, 5)];
		json["count"] = count;
		break;
	case TIMELINE_EVENT_TYPE::BALL:
		json["direction"] = ToKeyOrRandom(DIRECTION_KEYS, 4, direction);
		json["lane"] = lane;
		break;
	case TIMELINE_EVENT_TYPE::BLACKOUT:
	case TIMELINE_EVENT_TYPE::COMMERCIAL:
		json["duration"] = duration;
		break;
	case TIMELINE_EVENT_TYPE::TV_CARD:
		json["card"] = GetCardKey(card);
		json["duration"] = duration;
		break;
	case TIMELINE_EVENT_TYPE::COUNT:
		break;
	}
	// 難しさの倍率は、変えたときだけ書く
	if (IsGimmick() && warningScale != 1.0f)
	{
		json["warningScale"] = warningScale;
	}
	if (IsGimmick() && speedScale != 1.0f)
	{
		json["speedScale"] = speedScale;
	}
}

void TimelineEvent::FromJson(const nlohmann::json& json)
{
	time = json.value("time", time);
	type = static_cast<TIMELINE_EVENT_TYPE>(FindKey(TYPE_KEYS, static_cast<int>(TIMELINE_EVENT_TYPE::COUNT), json.value("type", std::string()), static_cast<int>(type)));
	count = json.value("count", count);
	ReadKeyOrRandom(json, "direction", DIRECTION_KEYS, 4, direction);
	ReadKeyOrRandom(json, "height", HEIGHT_KEYS, 2, height);
	lane = std::clamp(json.value("lane", lane), -1, 2);
	ReadKeyOrRandom(json, "side", SIDE_KEYS, 2, side);
	if (json.contains("pattern") && json["pattern"].is_string())
	{
		pattern = FindKey(PATTERN_KEYS, 6, json["pattern"].get<std::string>(), 0);
	}
	answerCount = std::clamp(json.value("answerCount", answerCount), 1, 3);
	isShuffle = json.value("shuffle", isShuffle);
	duration = json.value("duration", duration);
	if (json.contains("card") && json["card"].is_string())
	{
		card = static_cast<TV_CARD>(FindKey(CARD_KEYS, static_cast<int>(TV_CARD::COUNT), json["card"].get<std::string>(), 0));
	}
	warningScale = json.value("warningScale", warningScale);
	speedScale = json.value("speedScale", speedScale);
}

std::string TimelineEvent::Describe() const
{
	char buffer[128] = {};
	switch (type)
	{
	case TIMELINE_EVENT_TYPE::WEIGHTS:
		std::snprintf(buffer, sizeof(buffer), "%d 個", count);
		break;
	case TIMELINE_EVENT_TYPE::LASER:
		std::snprintf(buffer, sizeof(buffer), "%s %s", ToKeyOrRandom(DIRECTION_KEYS, 4, direction), ToKeyOrRandom(HEIGHT_KEYS, 2, height));
		break;
	case TIMELINE_EVENT_TYPE::PILLAR:
		std::snprintf(buffer, sizeof(buffer), "%s 入る側 %s", ToKeyOrRandom(DIRECTION_KEYS, 4, direction), ToKeyOrRandom(SIDE_KEYS, 2, side));
		break;
	case TIMELINE_EVENT_TYPE::LIGHT_WALL:
		std::snprintf(buffer, sizeof(buffer), "%s 列 %d %s", ToKeyOrRandom(DIRECTION_KEYS, 4, direction), lane, ToKeyOrRandom(HEIGHT_KEYS, 2, height));
		break;
	case TIMELINE_EVENT_TYPE::QUIZ:
		std::snprintf(buffer, sizeof(buffer), "正解 %d 枚%s", answerCount, isShuffle ? " 入れ替えあり" : "");
		break;
	case TIMELINE_EVENT_TYPE::DISCHARGE:
		std::snprintf(buffer, sizeof(buffer), "%s %d", PATTERN_KEYS[std::clamp(pattern, 0, 5)], count);
		break;
	case TIMELINE_EVENT_TYPE::BALL:
		std::snprintf(buffer, sizeof(buffer), "%s 列 %d", ToKeyOrRandom(DIRECTION_KEYS, 4, direction), lane);
		break;
	case TIMELINE_EVENT_TYPE::BLACKOUT:
	case TIMELINE_EVENT_TYPE::COMMERCIAL:
		std::snprintf(buffer, sizeof(buffer), "%.1f 秒", duration);
		break;
	case TIMELINE_EVENT_TYPE::TV_CARD:
		std::snprintf(buffer, sizeof(buffer), "%s %.1f 秒", GetCardKey(card), duration);
		break;
	case TIMELINE_EVENT_TYPE::COUNT:
		break;
	}
	return buffer;
}

const char* TimelineEvent::GetTypeName(TIMELINE_EVENT_TYPE type)
{
	const int index = std::clamp(static_cast<int>(type), 0, static_cast<int>(TIMELINE_EVENT_TYPE::COUNT) - 1);
	return TYPE_NAMES[index];
}

const char* TimelineEvent::GetTypeKey(TIMELINE_EVENT_TYPE type)
{
	const int index = std::clamp(static_cast<int>(type), 0, static_cast<int>(TIMELINE_EVENT_TYPE::COUNT) - 1);
	return TYPE_KEYS[index];
}

const char* TimelineEvent::GetCardKey(TV_CARD card)
{
	const int index = std::clamp(static_cast<int>(card), 0, static_cast<int>(TV_CARD::COUNT) - 1);
	return CARD_KEYS[index];
}

bool TimelineEvent::IsGimmick() const
{
	return type != TIMELINE_EVENT_TYPE::BLACKOUT && type != TIMELINE_EVENT_TYPE::COMMERCIAL && type != TIMELINE_EVENT_TYPE::TV_CARD;
}
