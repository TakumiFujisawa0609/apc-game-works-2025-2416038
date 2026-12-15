#include "Game/Player/PlayerController.h"

#include <cmath>
#include <nlohmann/json.hpp>
#include "Engine/Core/Time.h"
#include "Engine/Debug/Debug.h"
#include "Engine/Math/Color.h"
#include "Engine/Math/Mathf.h"
#include "Engine/Math/Quaternion.h"
#include "Engine/Physics/CharacterController.h"
#include "Engine/Physics/CollisionFlags.h"
#include "Engine/Physics/Physics.h"
#include "Engine/Rendering/Camera.h"
#include "Engine/Rendering/Gizmos.h"
#include "Engine/Scene/Transform.h"
#include "Engine/Audio/AudioSource.h"
#include "Engine/Core/Resources.h"
#include "Game/Audio/GameAudio.h"
#include "Game/Common/GameInput.h"

#ifdef USE_DEBUG_TOOLS
#include <imgui/imgui.h>
#endif

namespace
{
	/// <summary>
	/// 状態の表示名
	/// </summary>
	/// <param name="state">状態</param>
	/// <returns>状態の表示名</returns>
	const char* GetStateName(PLAYER_STATE state)
	{
		switch (state)
		{
		case PLAYER_STATE::IDLE: return "IDLE（待機）";
		case PLAYER_STATE::MOVE: return "MOVE（移動）";
		case PLAYER_STATE::JUMP: return "JUMP（上昇）";
		case PLAYER_STATE::FALL: return "FALL（落下）";
		}
		return "?";
	}

	// 入力があるとみなす最小の大きさ（の 2 乗）
	constexpr float INPUT_EPSILON_SQUARED = 1.0e-4f;
}

PlayerController::PlayerController()
{
}

const char* PlayerController::GetTypeName() const
{
	return "PlayerController";
}

void PlayerController::Awake()
{
	controller_ = GetComponent<CharacterController>();
	if (controller_ == nullptr)
	{
		Debug::LogError("PlayerController には CharacterController が必要です");
	}

	// 調整済みのパラメータがあれば読み込む
	LoadParameters();
}

void PlayerController::Start()
{
	respawnPosition_ = GetTransform()->GetPosition();

	// ジャンプの効果音（音源は同じオブジェクトの AudioSource。無ければ鳴らさない）
	audioSource_ = GetComponent<AudioSource>();
	jumpSound_ = Resources::LoadAudioClip(GameAudio::JUMP_SE_PATH);
}

void PlayerController::Update()
{
	const float deltaTime = Time::GetDeltaTime();
	if (controller_ == nullptr || deltaTime <= 0.0f)
	{
		return;
	}

	isGrounded_ = controller_->IsGrounded();
	const float previousVerticalVelocity = verticalVelocity_;

	// 入力 → 速度
	const Vector3 moveInput = GetWorldMoveInput();
	lastMoveInput_ = moveInput;
	UpdateHorizontalVelocity(moveInput, deltaTime);
	UpdateRotation(moveInput, deltaTime);
	UpdateJump(deltaTime);
	ApplyGravity(deltaTime);

	// 移動
	const Vector3 motion = (horizontalVelocity_ + Vector3::UP * verticalVelocity_) * deltaTime;
	const unsigned int flags = controller_->Move(motion);
	isGrounded_ = controller_->IsGrounded();

	// 天井に当たったら上昇をやめる
	if ((flags & CollisionFlags::ABOVE) != 0 && verticalVelocity_ > 0.0f)
	{
		verticalVelocity_ = 0.0f;
	}
	// 接地中は軽く押し付け続ける
	if (isGrounded_ && verticalVelocity_ < 0.0f)
	{
		verticalVelocity_ = GROUNDED_STICK_VELOCITY;
	}
	// 壁に押し付けている間に速度がたまらないよう、実際に動けた分に合わせる
	if ((flags & CollisionFlags::SIDES) != 0)
	{
		const Vector3 actual = controller_->GetVelocity();
		const Vector3 actualHorizontal(actual.x, 0.0f, actual.z);
		if (actualHorizontal.SqrMagnitude() < horizontalVelocity_.SqrMagnitude())
		{
			horizontalVelocity_ = actualHorizontal;
		}
	}

	UpdateState();

#ifdef USE_DEBUG_TOOLS
	// ジャンプの最高点の高さを測る（上昇から下降に変わった瞬間）
	const float height = GetTransform()->GetPosition().y;
	if (previousVerticalVelocity > 0.0f && verticalVelocity_ <= 0.0f)
	{
		lastJumpPeak_ = height - jumpStartHeight_;
	}

	verticalSpeedHistory_[historyIndex_] = verticalVelocity_;
	horizontalSpeedHistory_[historyIndex_] = horizontalVelocity_.Magnitude();
	historyIndex_ = (historyIndex_ + 1) % HISTORY_COUNT;
#endif
}

void PlayerController::OnDrawGizmos()
{
	const Vector3 position = GetTransform()->GetPosition();
	const Vector3 base = position + Vector3::UP * 0.05f;

	// 速度（水色）と入力の向き（黄色）
	Gizmos::SetColor(Color::CYAN);
	Gizmos::DrawArrow(base, horizontalVelocity_ * 0.3f);
	Gizmos::SetColor(Color::YELLOW);
	Gizmos::DrawArrow(base, lastMoveInput_ * 1.5f);

	// 前方向（白）
	Gizmos::SetColor(Color::WHITE);
	Gizmos::DrawArrow(position + Vector3::UP * 1.0f, GetTransform()->GetForward() * 0.8f);

	// 接地中の地面の法線（緑）
	if (controller_ != nullptr && isGrounded_)
	{
		Gizmos::SetColor(Color::GREEN);
		Gizmos::DrawArrow(position, controller_->GetGroundNormal());
	}

	// ジャンプの最高到達点の目安（赤い円）
	Gizmos::SetColor(Color(1.0f, 0.3f, 0.3f, 0.7f));
	Gizmos::DrawCircle(position + Vector3::UP * jumpHeight_, Vector3::UP, 0.3f);

	// リスポーン位置（マゼンタ）
	Gizmos::SetColor(Color::MAGENTA);
	Gizmos::DrawCross(respawnPosition_, 0.4f);
}

void PlayerController::OnInspectorGUI()
{
#ifdef USE_DEBUG_TOOLS
	if (ImGui::TreeNodeEx("状態", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("状態: %s", GetStateName(state_));
		ImGui::Text("接地: %s", isGrounded_ ? "はい" : "いいえ");
		ImGui::Text("横の速さ: %.2f m/s", horizontalVelocity_.Magnitude());
		ImGui::Text("縦の速さ: %.2f m/s", verticalVelocity_);
		ImGui::Text("コヨーテ残り: %.3f 秒　先行入力残り: %.3f 秒", coyoteTimer_, jumpBufferTimer_);
		ImGui::Text("ジャンプ回数: %d / %d", jumpCount_, maxJumpCount_);
		ImGui::Text("ジャンプ初速: %.2f m/s", std::sqrt(2.0f * GetGravityMagnitude() * jumpHeight_));
		ImGui::Text("前回のジャンプの高さ: %.2f m（設定 %.2f m）", lastJumpPeak_, jumpHeight_);

		ImGui::PlotLines("##Vertical", verticalSpeedHistory_.data(), HISTORY_COUNT, historyIndex_,
			"縦の速さ", -maxFallSpeed_ * 0.5f, 15.0f, ImVec2(-1.0f, 60.0f));
		ImGui::PlotLines("##Horizontal", horizontalSpeedHistory_.data(), HISTORY_COUNT, historyIndex_,
			"横の速さ", 0.0f, moveSpeed_ * 1.5f, ImVec2(-1.0f, 60.0f));

		if (ImGui::Button("リスポーン"))
		{
			Respawn();
		}
		ImGui::SameLine();
		if (ImGui::Button("今の位置をリスポーン位置にする"))
		{
			respawnPosition_ = GetTransform()->GetPosition();
		}
		ImGui::TreePop();
	}

	if (ImGui::TreeNodeEx("移動", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::SliderFloat("走る速さ", &moveSpeed_, 0.0f, 20.0f);
		ImGui::SliderFloat("加速", &acceleration_, 0.0f, 200.0f);
		ImGui::SliderFloat("減速", &deceleration_, 0.0f, 200.0f);
		ImGui::SliderFloat("空中制御", &airControl_, 0.0f, 1.0f);
		ImGui::SliderFloat("旋回の速さ(度/秒)", &rotationSpeed_, 0.0f, 2000.0f);
		ImGui::TreePop();
	}

	if (ImGui::TreeNodeEx("ジャンプ", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::SliderFloat("ジャンプの高さ", &jumpHeight_, 0.0f, 10.0f);
		ImGui::SliderInt("ジャンプできる回数", &maxJumpCount_, 1, 5);
		ImGui::SliderFloat("重力倍率", &gravityScale_, 0.1f, 5.0f);
		ImGui::SliderFloat("落下中の重力倍率", &fallGravityMultiplier_, 1.0f, 5.0f);
		ImGui::SliderFloat("小ジャンプの重力倍率", &lowJumpGravityMultiplier_, 1.0f, 5.0f);
		ImGui::SliderFloat("最大落下速度", &maxFallSpeed_, 1.0f, 100.0f);
		ImGui::SliderFloat("コヨーテタイム(秒)", &coyoteTime_, 0.0f, 0.5f);
		ImGui::SliderFloat("先行入力(秒)", &jumpBufferTime_, 0.0f, 0.5f);
		ImGui::TreePop();
	}
#endif
}

bool PlayerController::HasParameters() const
{
	return true;
}

void PlayerController::ToJson(nlohmann::json& json) const
{
	json["moveSpeed"] = moveSpeed_;
	json["acceleration"] = acceleration_;
	json["deceleration"] = deceleration_;
	json["airControl"] = airControl_;
	json["rotationSpeed"] = rotationSpeed_;
	json["jumpHeight"] = jumpHeight_;
	json["gravityScale"] = gravityScale_;
	json["fallGravityMultiplier"] = fallGravityMultiplier_;
	json["lowJumpGravityMultiplier"] = lowJumpGravityMultiplier_;
	json["maxFallSpeed"] = maxFallSpeed_;
	json["coyoteTime"] = coyoteTime_;
	json["jumpBufferTime"] = jumpBufferTime_;
	json["maxJumpCount"] = maxJumpCount_;
}

void PlayerController::FromJson(const nlohmann::json& json)
{
	moveSpeed_ = json.value("moveSpeed", moveSpeed_);
	acceleration_ = json.value("acceleration", acceleration_);
	deceleration_ = json.value("deceleration", deceleration_);
	airControl_ = json.value("airControl", airControl_);
	rotationSpeed_ = json.value("rotationSpeed", rotationSpeed_);
	jumpHeight_ = json.value("jumpHeight", jumpHeight_);
	gravityScale_ = json.value("gravityScale", gravityScale_);
	fallGravityMultiplier_ = json.value("fallGravityMultiplier", fallGravityMultiplier_);
	lowJumpGravityMultiplier_ = json.value("lowJumpGravityMultiplier", lowJumpGravityMultiplier_);
	maxFallSpeed_ = json.value("maxFallSpeed", maxFallSpeed_);
	coyoteTime_ = json.value("coyoteTime", coyoteTime_);
	jumpBufferTime_ = json.value("jumpBufferTime", jumpBufferTime_);
	maxJumpCount_ = json.value("maxJumpCount", maxJumpCount_);
}

void PlayerController::Respawn()
{
	if (controller_ != nullptr)
	{
		controller_->Teleport(respawnPosition_);
	}
	else
	{
		GetTransform()->SetPosition(respawnPosition_);
	}
	horizontalVelocity_ = Vector3::ZERO;
	verticalVelocity_ = 0.0f;
	coyoteTimer_ = 0.0f;
	jumpBufferTimer_ = 0.0f;
	jumpCount_ = 0;
	++respawnCount_;
	isGrounded_ = false;
	Debug::Log("プレイヤーをリスポーンしました");
}

void PlayerController::SetRespawnPosition(const Vector3& position)
{
	respawnPosition_ = position;
}

PLAYER_STATE PlayerController::GetState() const
{
	return state_;
}

Vector3 PlayerController::GetVelocity() const
{
	return horizontalVelocity_ + Vector3::UP * verticalVelocity_;
}

Vector3 PlayerController::GetWorldMoveInput() const
{
	const Vector2 input = GameInput::GetMove();

	// カメラの向きを水平にしたものを「前」とする
	Vector3 forward = Vector3::FORWARD;
	if (const Camera* camera = Camera::GetMain())
	{
		Vector3 cameraForward = camera->GetTransform()->GetForward();
		cameraForward.y = 0.0f;
		if (cameraForward.SqrMagnitude() > INPUT_EPSILON_SQUARED)
		{
			forward = cameraForward.Normalized();
		}
	}
	const Vector3 right = Vector3::Cross(Vector3::UP, forward);
	return right * input.x + forward * input.y;
}

void PlayerController::UpdateHorizontalVelocity(const Vector3& moveInput, float deltaTime)
{
	const Vector3 targetVelocity = moveInput * moveSpeed_;

	const bool hasInput = moveInput.SqrMagnitude() > INPUT_EPSILON_SQUARED;
	float rate = hasInput ? acceleration_ : deceleration_;
	if (!isGrounded_)
	{
		rate *= airControl_;
	}
	horizontalVelocity_ = Vector3::MoveTowards(horizontalVelocity_, targetVelocity, rate * deltaTime);
}

void PlayerController::UpdateRotation(const Vector3& moveInput, float deltaTime)
{
	if (moveInput.SqrMagnitude() <= INPUT_EPSILON_SQUARED)
	{
		return;
	}
	Transform* transform = GetTransform();
	const Quaternion target = Quaternion::LookRotation(moveInput.Normalized(), Vector3::UP);
	transform->SetRotation(Quaternion::RotateTowards(transform->GetRotation(), target, rotationSpeed_ * deltaTime));
}

void PlayerController::UpdateJump(float deltaTime)
{
	// 先行入力：押してから jumpBufferTime_ 秒は「ジャンプしたい」を覚えておく
	if (GameInput::IsJumpPressed())
	{
		jumpBufferTimer_ = jumpBufferTime_;
	}
	else
	{
		jumpBufferTimer_ = Mathf::Max(0.0f, jumpBufferTimer_ - deltaTime);
	}

	// コヨーテタイム：足場から落ちても coyoteTime_ 秒は地上ジャンプできる
	if (isGrounded_ && verticalVelocity_ <= 0.0f)
	{
		coyoteTimer_ = coyoteTime_;
		jumpCount_ = 0;
	}
	else
	{
		coyoteTimer_ = Mathf::Max(0.0f, coyoteTimer_ - deltaTime);
		// ジャンプせずに落ちた場合、猶予が切れたら地上ジャンプの分を使ったことにする
		if (coyoteTimer_ <= 0.0f && jumpCount_ == 0)
		{
			jumpCount_ = 1;
		}
	}

	if (jumpBufferTimer_ <= 0.0f)
	{
		return;
	}

	const bool canGroundJump = coyoteTimer_ > 0.0f && jumpCount_ == 0;
	const bool canAirJump = !canGroundJump && jumpCount_ >= 1 && jumpCount_ < maxJumpCount_;
	if (!canGroundJump && !canAirJump)
	{
		return;
	}

	// 最高点がちょうど jumpHeight_ になる初速 v = √(2gh)
	verticalVelocity_ = std::sqrt(2.0f * GetGravityMagnitude() * jumpHeight_);
	++jumpCount_;
	coyoteTimer_ = 0.0f;
	jumpBufferTimer_ = 0.0f;
	isGrounded_ = false;
	if (audioSource_ != nullptr)
	{
		audioSource_->PlayOneShot(jumpSound_);
	}

#ifdef USE_DEBUG_TOOLS
	jumpStartHeight_ = GetTransform()->GetPosition().y;
#endif
}

void PlayerController::ApplyGravity(float deltaTime)
{
	float multiplier = 1.0f;
	if (verticalVelocity_ < 0.0f)
	{
		multiplier = fallGravityMultiplier_;
	}
	else if (verticalVelocity_ > 0.0f && !GameInput::IsJumpHeld())
	{
		multiplier = lowJumpGravityMultiplier_;
	}

	verticalVelocity_ -= GetGravityMagnitude() * multiplier * deltaTime;
	verticalVelocity_ = Mathf::Max(verticalVelocity_, -maxFallSpeed_);
}

void PlayerController::UpdateState()
{
	if (isGrounded_)
	{
		state_ = horizontalVelocity_.SqrMagnitude() > 0.01f ? PLAYER_STATE::MOVE : PLAYER_STATE::IDLE;
	}
	else
	{
		state_ = verticalVelocity_ > 0.0f ? PLAYER_STATE::JUMP : PLAYER_STATE::FALL;
	}
}

float PlayerController::GetGravityMagnitude() const
{
	return Mathf::Abs(Physics::GetGravity().y) * gravityScale_;
}

int PlayerController::GetRespawnCount() const
{
	return respawnCount_;
}

void PlayerController::AddImpulse(const Vector3& velocity)
{
	horizontalVelocity_ += Vector3(velocity.x, 0.0f, velocity.z);
	verticalVelocity_ += velocity.y;
	if (velocity.y > 0.0f)
	{
		// 上へ飛ばしたときは、接地の押し付けとコヨーテタイムで地面に戻されないように
		isGrounded_ = false;
		coyoteTimer_ = 0.0f;
	}
}

bool PlayerController::IsGrounded() const
{
	return isGrounded_;
}
