#include "Game/Flow/GameFlow.h"

#include <cmath>
#include <string>
#include <nlohmann/json.hpp>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/UI/UIMenu.h"
#include "Game/Common/GameInput.h"
#include "Game/Effect/DamageEffect.h"
#include "Game/Gimmick/GimmickSpawner.h"
#include "Game/Player/PlayerAnimation.h"
#include "Game/Player/PlayerHealth.h"
#include "Game/Stage/PanelGrid.h"
#include "Game/UI/GameHud.h"
#include "Game/UI/PauseMenu.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// メッセージの色
	const Color COUNTDOWN_COLOR = Color(0.6f, 1.0f, 1.0f);
	const Color START_COLOR = Color(1.0f, 0.95f, 0.3f);
	const Color DANGER_COLOR = Color(1.0f, 0.35f, 0.25f);

	// クリアしたときにパネルを光らせる色
	const Color CLEAR_FLASH_COLOR = Color(1.0f, 0.85f, 0.3f);

	// 状態の表示名
	const char* const STATE_NAMES[] = { "READY", "PLAYING", "CLEAR", "GAME_OVER" };
}

GameFlow::GameFlow(const GameFlowContext& context)
	: context_(context)
{
}

const char* GameFlow::GetTypeName() const
{
	return "GameFlow";
}

void GameFlow::Awake()
{
	LoadParameters();
}

void GameFlow::Start()
{
	if (context_.health != nullptr)
	{
		context_.health->SetOnDamaged([this](int hp) { OnDamaged(hp); });
		context_.health->SetOnDied([this]() { ChangeState(GAME_STATE::GAME_OVER); });
	}
	ChangeState(GAME_STATE::READY);
}

void GameFlow::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	stateTimer_ += deltaTime;
	switch (state_)
	{
	case GAME_STATE::READY:
		UpdateReady(deltaTime);
		break;
	case GAME_STATE::PLAYING:
		UpdatePlaying(deltaTime);
		break;
	case GAME_STATE::CLEAR:
	case GAME_STATE::GAME_OVER:
		UpdateFinished(deltaTime);
		break;
	}
	if (context_.hud != nullptr)
	{
		context_.hud->SetRemainingTime(GetRemainingTime(), GetRemainingTime() <= DANGER_TIME);
	}
}

void GameFlow::OnDestroy()
{
	// 操作を止めたままタイトルへ戻っても、次のシーンで動けるように
	GameInput::SetEnabled(true);
}

void GameFlow::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("状態: %s　経過: %.1f 秒　残り: %.1f 秒", STATE_NAMES[static_cast<int>(state_)], elapsedTime_, GetRemainingTime());
	ImGui::SliderFloat("制限時間(秒)", &timeLimit_, 10.0f, 600.0f, "%.0f");
	ImGui::SliderFloat("カウントダウン(秒)", &countdownTime_, 0.0f, 5.0f);
	if (state_ == GAME_STATE::PLAYING)
	{
		if (ImGui::Button("+30 秒進める"))
		{
			SetElapsedTime(elapsedTime_ + 30.0f);
		}
		ImGui::SameLine();
		if (ImGui::Button("残り 35 秒へ"))
		{
			SetElapsedTime(timeLimit_ - 35.0f);
		}
		ImGui::SameLine();
		if (ImGui::Button("クリアにする"))
		{
			ChangeState(GAME_STATE::CLEAR);
		}
	}
#endif
}

bool GameFlow::HasParameters() const
{
	return true;
}

void GameFlow::ToJson(nlohmann::json& json) const
{
	json["timeLimit"] = timeLimit_;
	json["countdownTime"] = countdownTime_;
}

void GameFlow::FromJson(const nlohmann::json& json)
{
	timeLimit_ = json.value("timeLimit", timeLimit_);
	countdownTime_ = json.value("countdownTime", countdownTime_);
}

GAME_STATE GameFlow::GetState() const
{
	return state_;
}

bool GameFlow::IsPlaying() const
{
	return state_ == GAME_STATE::PLAYING;
}

float GameFlow::GetElapsedTime() const
{
	return elapsedTime_;
}

float GameFlow::GetRemainingTime() const
{
	return Mathf::Max(timeLimit_ - elapsedTime_, 0.0f);
}

void GameFlow::SetElapsedTime(float time)
{
	elapsedTime_ = Mathf::Clamp(time, 0.0f, timeLimit_);
	// 残り 30 秒より前へ戻したら、もう一度知らせる
	if (GetRemainingTime() > DANGER_TIME)
	{
		hasAnnouncedDanger_ = false;
	}
}

void GameFlow::ChangeState(GAME_STATE state)
{
	state_ = state;
	stateTimer_ = 0.0f;
	switch (state)
	{
	case GAME_STATE::READY:
		// カウントダウンの間は動けない（スタートの合図より先に走り出すのを防ぐ）
		GameInput::SetEnabled(false);
		elapsedTime_ = 0.0f;
		lastCountdown_ = -1;
		break;

	case GAME_STATE::PLAYING:
		// ギミックは GameDirector が、進行表に沿って出す
		GameInput::SetEnabled(true);
		if (context_.hud != nullptr)
		{
			context_.hud->ShowMessage("START!", START_COLOR, 1.0f, "4 分間、生き残れ！");
		}
		if (context_.grid != nullptr)
		{
			context_.grid->FlashAll(Color::WHITE, 0.4f);
		}
		break;

	case GAME_STATE::CLEAR:
		GameInput::SetEnabled(false);
		elapsedTime_ = timeLimit_;
		// 生き残ったので、残っているギミックは消して勝ちの演出を見せる
		if (context_.gimmicks != nullptr)
		{
			context_.gimmicks->SetAutoRunning(false);
			context_.gimmicks->ClearAll();
		}
		if (context_.health != nullptr)
		{
			context_.health->SetGodMode(true);
		}
		if (context_.animation != nullptr)
		{
			context_.animation->PlayOverride(PLAYER_MOTION::VICTORY);
		}
		if (context_.grid != nullptr)
		{
			context_.grid->SetDanger(0.0f);
			context_.grid->FlashAll(CLEAR_FLASH_COLOR, 1.2f);
		}
		if (context_.hud != nullptr)
		{
			context_.hud->ShowResult(true);
		}
		Debug::Log("クリア！");
		break;

	case GAME_STATE::GAME_OVER:
		GameInput::SetEnabled(false);
		if (context_.gimmicks != nullptr)
		{
			context_.gimmicks->SetAutoRunning(false);
		}
		if (context_.animation != nullptr)
		{
			context_.animation->PlayOverride(PLAYER_MOTION::DEAD);
		}
		if (context_.grid != nullptr)
		{
			// 番組の放送事故のように、床の映像を乱れさせる
			context_.grid->SetDanger(1.0f);
			context_.grid->SetGlitch(0.6f);
		}
		// 結果（暗くする・GAME OVER・メニュー）は、やられた動きを見せ終わってから UpdateFinished で出す
		isDimStarted_ = false;
		dimTimer_ = 0.0f;
		Debug::Log("ゲームオーバー（" + std::to_string(elapsedTime_) + " 秒）");
		break;
	}
}

void GameFlow::UpdateReady(float deltaTime)
{
	(void)deltaTime;
	// 3, 2, 1 と 1 秒ごとに出す
	const int count = static_cast<int>(std::ceil(countdownTime_ - stateTimer_));
	if (count != lastCountdown_ && count > 0)
	{
		lastCountdown_ = count;
		if (context_.hud != nullptr)
		{
			context_.hud->ShowMessage(std::to_string(count), COUNTDOWN_COLOR, 0.9f);
		}
	}
	if (stateTimer_ >= countdownTime_)
	{
		ChangeState(GAME_STATE::PLAYING);
	}
}

void GameFlow::UpdatePlaying(float deltaTime)
{
	elapsedTime_ += deltaTime;
	const float remaining = GetRemainingTime();

	// 残り 30 秒：床を赤くして知らせる（最後の山場が始まった合図）
	if (remaining <= DANGER_TIME)
	{
		if (!hasAnnouncedDanger_)
		{
			hasAnnouncedDanger_ = true;
			if (context_.hud != nullptr)
			{
				context_.hud->ShowMessage("LAST 30!", DANGER_COLOR, 1.5f, "あと少し！");
			}
			if (context_.grid != nullptr)
			{
				context_.grid->FlashAll(DANGER_COLOR, 0.6f);
			}
		}
		if (context_.grid != nullptr)
		{
			context_.grid->SetDanger(Mathf::Clamp01((DANGER_TIME - remaining) / DANGER_FADE_TIME));
		}
	}
	else if (context_.grid != nullptr)
	{
		context_.grid->SetDanger(0.0f);
	}

	if (remaining <= 0.0f)
	{
		ChangeState(GAME_STATE::CLEAR);
	}
}

void GameFlow::UpdateFinished(float deltaTime)
{
	if (isResultShown_)
	{
		return;
	}

	if (state_ == GAME_STATE::GAME_OVER)
	{
		// 1. やられた動きを最後まで見せる（動きが無い・長すぎるときは、決めた時間で先へ進む）
		if (!isDimStarted_)
		{
			const bool isAnimationDone = context_.animation == nullptr || context_.animation->IsOverrideFinished();
			if (!isAnimationDone && stateTimer_ < DEATH_WAIT_MAX_TIME)
			{
				return;
			}
			// 2. 画面を暗くして「GAME OVER」を出す
			isDimStarted_ = true;
			dimTimer_ = 0.0f;
			if (context_.hud != nullptr)
			{
				context_.hud->ShowResult(false);
			}
			return;
		}
		// 3. 暗くなりきったら、メニューを出す
		dimTimer_ += deltaTime;
		if (dimTimer_ < RESULT_MENU_DELAY_AFTER_DIM)
		{
			return;
		}
	}
	else if (stateTimer_ < RESULT_DELAY)
	{
		return;
	}
	isResultShown_ = true;
	// 結果のメニューとポーズが重ならないよう、ポーズは止める
	if (context_.pauseMenu != nullptr)
	{
		context_.pauseMenu->SetEnabled(false);
	}
	if (context_.resultMenu != nullptr)
	{
		// 大きい「GAME CLEAR / GAME OVER」は HUD が上に出すので、メニューの見出しは記録にする
		const int survived = static_cast<int>(elapsedTime_);
		context_.resultMenu->SetTitle(state_ == GAME_STATE::CLEAR
			? "4 分間 生き残った！"
			: "記録 " + std::to_string(survived / 60) + " 分 " + std::to_string(survived % 60) + " 秒");
		context_.resultMenu->ResetSelection();
		context_.resultMenu->SetEnabled(true);
	}
}

void GameFlow::OnDamaged(int hp)
{
	if (context_.hud != nullptr)
	{
		context_.hud->SetHp(hp);
	}
	if (context_.damageEffect != nullptr)
	{
		// 最後の 1 つを失ったときは強めにする
		context_.damageEffect->Play(hp <= 0 ? 1.0f : 0.8f);
	}
}
