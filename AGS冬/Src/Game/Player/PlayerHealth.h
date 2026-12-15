#pragma once

#include <functional>
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class AudioClip;
class AudioSource;
class PanelGrid;
class PlayerController;
class Renderer;

// プレイヤーの体力（ハート）
// 当たったら減らし、しばらく無敵にして点滅させる。床から落ちたら 1 減らして、近くの乗れるパネルの上へ戻す。
// 体力が 0 になったことは onDied で知らせるだけで、ゲームオーバーの処理は GameFlow が受け持つ
// （「体力」と「ゲームの進行」を分けておくと、練習モードなどで体力を減らさない遊び方も作りやすい）。
class PlayerHealth : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="grid">床（落ちたときの戻り先を探す）</param>
	/// <param name="modelRenderer">点滅させる見た目</param>
	PlayerHealth(PanelGrid* grid, Renderer* modelRenderer);

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void Update() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// ダメージを受ける（無敵中・やられた後は受けない）
	/// </summary>
	/// <param name="knockback">吹き飛ばす速度（m/秒。0 なら吹き飛ばさない）</param>
	/// <returns>受けたら true</returns>
	bool TakeDamage(const Vector3& knockback = Vector3::ZERO);

	/// <summary>
	/// 今の体力
	/// </summary>
	/// <returns>今の体力</returns>
	int GetHp() const;

	/// <summary>
	/// 体力の最大
	/// </summary>
	/// <returns>体力の最大</returns>
	int GetMaxHp() const;

	/// <summary>
	/// 無敵中か
	/// </summary>
	/// <returns>無敵中なら true</returns>
	bool IsInvincible() const;

	/// <summary>
	/// やられたか（体力が 0）
	/// </summary>
	/// <returns>やられたなら true</returns>
	bool IsDead() const;

	/// <summary>
	/// ダメージを受けたときに呼ぶ処理を設定する（引数は残りの体力）
	/// </summary>
	/// <param name="onDamaged">呼ぶ処理</param>
	void SetOnDamaged(std::function<void(int)> onDamaged);

	/// <summary>
	/// 体力が 0 になったときに呼ぶ処理を設定する
	/// </summary>
	/// <param name="onDied">呼ぶ処理</param>
	void SetOnDied(std::function<void()> onDied);

	/// <summary>
	/// ダメージを受けないようにする（クリア後・デバッグ用）
	/// </summary>
	/// <param name="isGodMode">受けないなら true</param>
	void SetGodMode(bool isGodMode);

private:
	// 点滅の速さ（回/秒）
	static constexpr float BLINK_RATE = 12.0f;

	// 落ちたと判断する高さ（m。床の上面が 0）
	static constexpr float FALL_HEIGHT = -6.0f;

	// 戻すときにパネルの上面からどれだけ上に出すか（m）
	static constexpr float RESPAWN_HEIGHT = 2.5f;

	/// <summary>
	/// 落ちたプレイヤーを近くの乗れるパネルへ戻す
	/// </summary>
	void RespawnOnPanel();

	PanelGrid* grid_ = nullptr;
	Renderer* modelRenderer_ = nullptr;
	PlayerController* controller_ = nullptr;
	AudioSource* audioSource_ = nullptr;
	AudioClip* damageSound_ = nullptr;

	// 調整用パラメータ
	int maxHp_ = 3;
	float invincibleTime_ = 1.5f;	// 当たった後の無敵の時間（秒）

	int hp_ = 3;
	float invincibleTimer_ = 0.0f;
	bool isDead_ = false;
	bool isGodMode_ = false;
	std::function<void(int)> onDamaged_;
	std::function<void()> onDied_;
};
