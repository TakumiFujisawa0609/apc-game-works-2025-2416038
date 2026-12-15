#include "Game/Player/PlayerHealth.h"

#include <cmath>
#include <nlohmann/json.hpp>
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/EngineConfig.h"
#include "Engine/Core/Resources.h"
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Rendering/Renderer.h"
#include "Engine/Scene/Transform.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Player/PlayerController.h"
#include "Game/Stage/PanelGrid.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

PlayerHealth::PlayerHealth(PanelGrid* grid, Renderer* modelRenderer)
	: grid_(grid)
	, modelRenderer_(modelRenderer)
{
}

const char* PlayerHealth::GetTypeName() const
{
	return "PlayerHealth";
}

void PlayerHealth::Awake()
{
	LoadParameters();
	hp_ = maxHp_;
}

void PlayerHealth::Start()
{
	controller_ = GetComponent<PlayerController>();
	audioSource_ = GetComponent<AudioSource>();
	damageSound_ = Resources::LoadAudioClip(GameAudio::DAMAGE_SE_PATH);
}

void PlayerHealth::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	if (deltaTime <= 0.0f)
	{
		return;
	}

	// 無敵中は点滅させる（「今は当たらない」が見て分かるように）
	invincibleTimer_ = Mathf::Max(0.0f, invincibleTimer_ - deltaTime);
	if (modelRenderer_ != nullptr)
	{
		const bool isVisible = invincibleTimer_ <= 0.0f || std::fmod(invincibleTimer_ * BLINK_RATE, 1.0f) < 0.5f;
		modelRenderer_->SetEnabled(isVisible);
	}

	// 床から落ちた
	if (GetTransform()->GetPosition().y < FALL_HEIGHT)
	{
		// 無敵中に落ちたときは減らさない（当たって吹き飛んで落ちた、で 2 つ減るのは理不尽なので）
		if (!IsInvincible())
		{
			TakeDamage();
		}
		RespawnOnPanel();
	}
}

void PlayerHealth::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	ImGui::Text("体力: %d / %d　無敵の残り: %.2f 秒%s", hp_, maxHp_, invincibleTimer_, isDead_ ? "　（やられた）" : "");
	ImGui::SliderInt("体力の最大", &maxHp_, 1, 10);
	ImGui::SliderFloat("無敵の時間(秒)", &invincibleTime_, 0.0f, 5.0f);
	ImGui::Checkbox("ダメージを受けない", &isGodMode_);
	if (ImGui::Button("ダメージ"))
	{
		TakeDamage(-GetTransform()->GetForward() * 6.0f + Vector3::UP * 5.0f);
	}
	ImGui::SameLine();
	if (ImGui::Button("全回復"))
	{
		hp_ = maxHp_;
		isDead_ = false;
	}
#endif
}

bool PlayerHealth::HasParameters() const
{
	return true;
}

void PlayerHealth::ToJson(nlohmann::json& json) const
{
	json["maxHp"] = maxHp_;
	json["invincibleTime"] = invincibleTime_;
}

void PlayerHealth::FromJson(const nlohmann::json& json)
{
	maxHp_ = json.value("maxHp", maxHp_);
	invincibleTime_ = json.value("invincibleTime", invincibleTime_);
}

bool PlayerHealth::TakeDamage(const Vector3& knockback)
{
	if (isDead_ || isGodMode_ || IsInvincible())
	{
		return false;
	}
	hp_ = hp_ > 0 ? hp_ - 1 : 0;
	invincibleTimer_ = invincibleTime_;
	if (controller_ != nullptr && knockback.SqrMagnitude() > 0.0f)
	{
		controller_->AddImpulse(knockback);
	}
	if (audioSource_ != nullptr)
	{
		audioSource_->PlayOneShot(damageSound_);
	}
	Debug::Log("ダメージ！ 残りの体力 " + std::to_string(hp_));

	if (onDamaged_)
	{
		onDamaged_(hp_);
	}
	if (hp_ <= 0)
	{
		isDead_ = true;
		if (onDied_)
		{
			onDied_();
		}
	}
	return true;
}

int PlayerHealth::GetHp() const
{
	return hp_;
}

int PlayerHealth::GetMaxHp() const
{
	return maxHp_;
}

bool PlayerHealth::IsInvincible() const
{
	return invincibleTimer_ > 0.0f;
}

bool PlayerHealth::IsDead() const
{
	return isDead_;
}

void PlayerHealth::SetOnDamaged(std::function<void(int)> onDamaged)
{
	onDamaged_ = std::move(onDamaged);
}

void PlayerHealth::SetOnDied(std::function<void()> onDied)
{
	onDied_ = std::move(onDied);
}

void PlayerHealth::SetGodMode(bool isGodMode)
{
	isGodMode_ = isGodMode;
}

void PlayerHealth::RespawnOnPanel()
{
	if (controller_ == nullptr || grid_ == nullptr)
	{
		return;
	}
	const int index = grid_->FindNearestSolidPanel(GetTransform()->GetPosition());
	controller_->SetRespawnPosition(grid_->GetPanelTop(index) + Vector3::UP * RESPAWN_HEIGHT);
	controller_->Respawn();
}
