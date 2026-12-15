#include "Game/Player/PlayerAnimation.h"

#include <algorithm>
#include <cctype>
#include <string>
#include "Engine/Animation/Animator.h"
#include "Engine/Core/EngineConfig.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	// 動きの表示名
	const char* const MOTION_NAMES[] = { "IDLE", "RUN", "JUMP", "FALL", "DEAD", "VICTORY" };

	/// <summary>
	/// 小文字にした文字列
	/// </summary>
	/// <param name="text">元の文字列</param>
	/// <returns>小文字にした文字列</returns>
	std::string ToLower(std::string text)
	{
		std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return text;
	}
}

PlayerAnimation::PlayerAnimation(Animator* animator)
	: animator_(animator)
{
	clipIndices_.fill(-1);
}

const char* PlayerAnimation::GetTypeName() const
{
	return "PlayerAnimation";
}

void PlayerAnimation::Start()
{
	controller_ = GetComponent<PlayerController>();
}

void PlayerAnimation::LateUpdate()
{
	// 状態は Update で決まるので、その後（LateUpdate）で見た目に反映する
	// PlayerController が無いとき（タイトルの飾りなど）は、PlayOverride で決めた動きだけを見せる
	if (animator_ == nullptr || (controller_ == nullptr && !isOverridden_))
	{
		return;
	}
	if (!isResolved_ && !ResolveClips())
	{
		return;
	}
	const PLAYER_MOTION motion = isOverridden_ ? overrideMotion_ : GetMotion(controller_->GetState());
	if (hasPlayed_ && motion == playingMotion_)
	{
		return;
	}
	const int clipIndex = clipIndices_[static_cast<int>(motion)];
	if (clipIndex < 0)
	{
		return;
	}
	// 最初の 1 回は混ぜずにすぐ切り替える（出てきた瞬間に T ポーズから移るのを見せない）
	animator_->Play(clipIndex, hasPlayed_ ? FADE_TIME : 0.0f);
	animator_->SetLoop(IsLoopMotion(motion));
	playingMotion_ = motion;
	hasPlayed_ = true;
}

void PlayerAnimation::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("再生中: %s%s", MOTION_NAMES[static_cast<int>(playingMotion_)], isOverridden_ ? "（固定）" : "");
	if (animator_ != nullptr && isResolved_)
	{
		for (int i = 0; i < static_cast<int>(PLAYER_MOTION::COUNT); ++i)
		{
			const int clipIndex = clipIndices_[i];
			ImGui::Text("%-8s → %d: %s", MOTION_NAMES[i], clipIndex, clipIndex >= 0 ? animator_->GetClipName(clipIndex).c_str() : "（なし）");
		}
	}
	if (ImGui::Button("やられた"))
	{
		PlayOverride(PLAYER_MOTION::DEAD);
	}
	ImGui::SameLine();
	if (ImGui::Button("クリア"))
	{
		PlayOverride(PLAYER_MOTION::VICTORY);
	}
	ImGui::SameLine();
	if (ImGui::Button("戻す"))
	{
		ClearOverride();
	}
#endif
}

void PlayerAnimation::PlayOverride(PLAYER_MOTION motion)
{
	isOverridden_ = true;
	overrideMotion_ = motion;
}

void PlayerAnimation::ClearOverride()
{
	isOverridden_ = false;
}

bool PlayerAnimation::IsOverrideFinished() const
{
	if (!isOverridden_ || animator_ == nullptr)
	{
		return false;
	}
	// クリップが無ければ、待っても何も起きないので終わったことにする
	if (!isResolved_ || clipIndices_[static_cast<int>(overrideMotion_)] < 0)
	{
		return true;
	}
	// まだ切り替わっていない（前の動きの「終わり」を見ない。切り替えは LateUpdate）
	if (!hasPlayed_ || playingMotion_ != overrideMotion_)
	{
		return false;
	}
	return !IsLoopMotion(overrideMotion_) && animator_->IsFinished();
}

bool PlayerAnimation::ResolveClips()
{
	const int clipCount = animator_->GetClipCount();
	if (clipCount <= 0)
	{
		return false;
	}
	for (int motion = 0; motion < static_cast<int>(PLAYER_MOTION::COUNT); ++motion)
	{
		// 名前で探す
		for (int clip = 0; clip < clipCount; ++clip)
		{
			if (ToLower(animator_->GetClipName(clip)).find(CLIP_KEYWORDS[motion]) != std::string::npos)
			{
				clipIndices_[motion] = clip;
				break;
			}
		}
		// 名前で見つからなければ番号で
		if (clipIndices_[motion] < 0 && DEFAULT_CLIP_INDICES[motion] < clipCount)
		{
			clipIndices_[motion] = DEFAULT_CLIP_INDICES[motion];
		}
	}
	isResolved_ = true;
	return true;
}

PLAYER_MOTION PlayerAnimation::GetMotion(PLAYER_STATE state)
{
	switch (state)
	{
	case PLAYER_STATE::MOVE:
		return PLAYER_MOTION::RUN;
	case PLAYER_STATE::JUMP:
		return PLAYER_MOTION::JUMP;
	case PLAYER_STATE::FALL:
		return PLAYER_MOTION::FALL;
	case PLAYER_STATE::IDLE:
	default:
		return PLAYER_MOTION::IDLE;
	}
}

bool PlayerAnimation::IsLoopMotion(PLAYER_MOTION motion)
{
	return motion == PLAYER_MOTION::IDLE || motion == PLAYER_MOTION::RUN || motion == PLAYER_MOTION::FALL;
}
