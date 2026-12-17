#pragma once

#include <string>
#include <nlohmann/json_fwd.hpp>

// タイムラインのイベントの種類
enum class TIMELINE_EVENT_TYPE
{
	WEIGHTS,		// 重り
	LASER,			// 横レーザー
	PILLAR,			// 縦レーザー
	LIGHT_WALL,		// 光の壁
	QUIZ,			// クイズ
	DISCHARGE,		// 放電パネル
	BALL,			// 転がる鉄球
	BLACKOUT,		// 停電
	COMMERCIAL,		// CM（ひと休み）
	TV_CARD,		// テレビにカードを出すだけ（START・LAST 30 など）
	COUNT,
};

// テレビに出すカード（TV_CARD で使う）
enum class TV_CARD
{
	START,
	LAST_30,
	CLEAR,
	COUNT,
};

// タイムラインの 1 つのイベント（「何秒に、何を、どう出すか」）
// 値が -1 のものは、出すときにばらばらに決める。
struct TimelineEvent
{
	float time = 0.0f;										// ゲームが始まってからの時間（秒）
	TIMELINE_EVENT_TYPE type = TIMELINE_EVENT_TYPE::WEIGHTS;
	int count = 2;					// 数（重りの数・放電のばらばらの枚数）
	int direction = -1;				// 向き（SWEEP_DIRECTION の番号。-1 でばらばら）
	int height = -1;				// 高さ（0：低い / 下、1：高い / 上。-1 でばらばら）
	int lane = -1;					// 列（0〜2。-1 でばらばら）
	int side = -1;					// 縦レーザーが入ってくる側（PILLAR_SIDE の番号。-1 でばらばら）
	int pattern = 0;				// 放電の並べ方（DISCHARGE_PATTERN の番号）
	int answerCount = 2;			// クイズの正解のパネルの数
	bool isShuffle = false;			// クイズの途中で果物を入れ替えるか
	float duration = 10.0f;		// 長さ（停電・CM・カード。秒）
	TV_CARD card = TV_CARD::START;	// 出すカード（TV_CARD のとき）
	float warningScale = 1.0f;		// 予告の長さの倍率（小さいほど難しい）
	float speedScale = 1.0f;		// 速さの倍率（大きいほど難しい）

	/// <summary>
	/// JSON にする（種類に関係する値だけを書く）
	/// </summary>
	/// <param name="json">書く先</param>
	void ToJson(nlohmann::json& json) const;

	/// <summary>
	/// JSON から読む（書いていない値は既定のまま）
	/// </summary>
	/// <param name="json">読む元</param>
	void FromJson(const nlohmann::json& json);

	/// <summary>
	/// 一覧に出す短い説明（ImGui 用）
	/// </summary>
	/// <returns>説明</returns>
	std::string Describe() const;

	/// <summary>
	/// 種類の表示名
	/// </summary>
	/// <param name="type">種類</param>
	/// <returns>表示名</returns>
	static const char* GetTypeName(TIMELINE_EVENT_TYPE type);

	/// <summary>
	/// 種類の JSON での名前
	/// </summary>
	/// <param name="type">種類</param>
	/// <returns>名前</returns>
	static const char* GetTypeKey(TIMELINE_EVENT_TYPE type);

	/// <summary>
	/// カードの JSON での名前
	/// </summary>
	/// <param name="card">カード</param>
	/// <returns>名前</returns>
	static const char* GetCardKey(TV_CARD card);

	/// <summary>
	/// ギミックを出すイベントか（停電・CM・カード以外）
	/// </summary>
	/// <returns>ギミックなら true</returns>
	bool IsGimmick() const;
};
