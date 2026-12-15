#pragma once

#include <array>
#include "Engine/Core/EngineConfig.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class CharacterController;
class AudioClip;
class AudioSource;

// プレイヤーの状態
enum class PLAYER_STATE
{
	IDLE,	// 地上で止まっている
	MOVE,	// 地上で動いている
	JUMP,	// 上昇中
	FALL,	// 落下中
};

// プレイヤーの操作（カメラ基準の移動・ジャンプ）
// 同じ GameObject に CharacterController が必要。パラメータは ImGui で調整して JSON に保存できる。
class PlayerController : public Component
{
public:
	PlayerController();

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void Update() override;
	void OnDrawGizmos() override;
	void OnInspectorGUI() override;

	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// リスポーン位置に戻す
	/// </summary>
	void Respawn();

	/// <summary>
	/// リスポーン位置を設定する
	/// </summary>
	/// <param name="position">足元の位置</param>
	void SetRespawnPosition(const Vector3& position);

	/// <summary>
	/// 今の状態
	/// </summary>
	/// <returns>今の状態</returns>
	PLAYER_STATE GetState() const;

	/// <summary>
	/// 今の速度
	/// </summary>
	/// <returns>今の速度</returns>
	Vector3 GetVelocity() const;

	/// <summary>
	/// リスポーンした回数（落下したとき）
	/// </summary>
	/// <returns>リスポーンした回数</returns>
	int GetRespawnCount() const;

	/// <summary>
	/// 速度をいきなり変える（当たって吹き飛ぶとき。Unity の Rigidbody.AddForce(ForceMode.VelocityChange) に近い）
	/// </summary>
	/// <param name="velocity">足す速度（m/秒）</param>
	void AddImpulse(const Vector3& velocity);

	/// <summary>
	/// 接地しているか
	/// </summary>
	/// <returns>接地していれば true</returns>
	bool IsGrounded() const;

private:
	// 接地中に下へ押し付け続ける速度（坂や段差で浮かないように）
	static constexpr float GROUNDED_STICK_VELOCITY = -2.0f;

	/// <summary>
	/// 移動入力をカメラの向きに合わせてワールドの向きにする
	/// </summary>
	/// <returns>移動したい向き（長さは入力の強さ、0〜1）</returns>
	Vector3 GetWorldMoveInput() const;

	/// <summary>
	/// 水平方向の速度を更新する（加速・減速）
	/// </summary>
	/// <param name="moveInput">移動したい向き</param>
	/// <param name="deltaTime">経過時間</param>
	void UpdateHorizontalVelocity(const Vector3& moveInput, float deltaTime);

	/// <summary>
	/// 向きを移動方向へ回す
	/// </summary>
	/// <param name="moveInput">移動したい向き</param>
	/// <param name="deltaTime">経過時間</param>
	void UpdateRotation(const Vector3& moveInput, float deltaTime);

	/// <summary>
	/// ジャンプの判定（コヨーテタイム・先行入力・多段ジャンプ）
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void UpdateJump(float deltaTime);

	/// <summary>
	/// 重力をかける（落下中・ボタンを離したときは強める）
	/// </summary>
	/// <param name="deltaTime">経過時間</param>
	void ApplyGravity(float deltaTime);

	/// <summary>
	/// 状態を更新する
	/// </summary>
	void UpdateState();

	/// <summary>
	/// 重力加速度の大きさ（Physics の重力 × 倍率）
	/// </summary>
	/// <returns>重力加速度の大きさ（Physics の重力 × 倍率）</returns>
	float GetGravityMagnitude() const;

	// ---- 調整用パラメータ ----
	float moveSpeed_ = 6.0f;	// パネル 1 枚（6 m）を 1 秒で渡れる速さ
	float acceleration_ = 40.0f;
	float deceleration_ = 50.0f;
	float airControl_ = 0.45f;
	float rotationSpeed_ = 720.0f;
	float jumpHeight_ = 1.6f;
	float gravityScale_ = 2.0f;
	float fallGravityMultiplier_ = 1.6f;
	float lowJumpGravityMultiplier_ = 2.5f;
	float maxFallSpeed_ = 30.0f;
	float coyoteTime_ = 0.12f;
	float jumpBufferTime_ = 0.12f;
	int maxJumpCount_ = 1;

	// ---- 状態 ----
	CharacterController* controller_ = nullptr;
	AudioSource* audioSource_ = nullptr;
	AudioClip* jumpSound_ = nullptr;
	Vector3 horizontalVelocity_;
	float verticalVelocity_ = 0.0f;
	float coyoteTimer_ = 0.0f;
	float jumpBufferTimer_ = 0.0f;
	int jumpCount_ = 0;
	bool isGrounded_ = false;
	PLAYER_STATE state_ = PLAYER_STATE::IDLE;
	Vector3 respawnPosition_;
	int respawnCount_ = 0;
	Vector3 lastMoveInput_;

#ifdef USE_DEBUG_TOOLS
	// グラフに残す数
	static constexpr int HISTORY_COUNT = 240;

	std::array<float, HISTORY_COUNT> verticalSpeedHistory_ = {};
	std::array<float, HISTORY_COUNT> horizontalSpeedHistory_ = {};
	int historyIndex_ = 0;
	float maxHeight_ = 0.0f;
	float jumpStartHeight_ = 0.0f;
	float lastJumpPeak_ = 0.0f;
#endif
};
