#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class Transform;

// プレイヤーの後ろ上から追いかける 3 人称のカメラ（マウス・右スティックで回せる）＋ 揺れ
// 近くから斜めに見るので、跳んだ高さやレーザー・壁の穴の高さが読み取りやすい。
// 代わりに後ろは見えないので、テレビが画面の外にあるときは TvIndicator が矢印で知らせる。
// 揺れは「トラウマ」方式（GDC 2016 "Math for Game Programmers: Juicing Your Cameras With Math"）：
// 当たるたびに trauma を足し、揺れの強さは trauma の 2 乗にする。小さい揺れは控えめに、大きい揺れははっきり出る。
class ThirdPersonCamera : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="target">追いかける相手（プレイヤー）</param>
	explicit ThirdPersonCamera(Transform* target);

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void LateUpdate() override;
	void OnDestroy() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 揺らす（足した量は時間とともに減る）
	/// </summary>
	/// <param name="amount">足す量（0〜1。0.3 で軽く、1 で大きく）</param>
	void AddTrauma(float amount);

private:
	/// <summary>
	/// マウス・右スティックで向きを回す
	/// </summary>
	/// <param name="deltaTime">経過時間（秒。スティック用）</param>
	void UpdateLook(float deltaTime);

	/// <summary>
	/// 遊んでいる間だけ、マウスカーソルを隠して画面の中央に固定する
	/// </summary>
	void UpdateCursorLock();

	/// <summary>
	/// 追いかける点（プレイヤーの足元から少し上）
	/// </summary>
	/// <returns>追いかける点</returns>
	Vector3 GetTargetFocus() const;

	Transform* target_ = nullptr;
	Vector3 focus_;
	Vector3 focusVelocity_;
	float yaw_ = 0.0f;				// 横の向き（度。0 で奥（テレビの方）を向く）
	float trauma_ = 0.0f;
	float shakeTime_ = 0.0f;
	bool hasLockedCursor_ = false;	// 自分がカーソルを固定したか（外すときに使う）

	// 調整用パラメータ
	float startYaw_ = 0.0f;			// 始めの横の向き（度。0 で奥のテレビの方を向く）
	float distance_ = 9.0f;			// 追いかける点からの距離（m）
	float pitch_ = 24.0f;			// 見下ろす角度（度。回すと変わる。始めの値）
	float minPitch_ = 2.0f;			// 見下ろす角度の下限（度）
	float maxPitch_ = 70.0f;		// 見下ろす角度の上限（度。上げると見下ろしに近づく）
	float focusHeight_ = 1.3f;		// 追いかける点の高さ（m。足元から）
	float smoothTime_ = 0.08f;		// 横に追いかける遅れ（秒）
	float verticalSmoothTime_ = 0.3f;	// 縦に追いかける遅れ（秒。跳ぶたびに画面が上下しすぎないよう、横より遅らせる）
	float fieldOfView_ = 55.0f;		// 画角（度）
	float mouseSensitivity_ = 0.12f;	// マウスの感度（度 / ピクセル）
	float stickSpeed_ = 150.0f;		// 右スティックで回る速さ（度 / 秒）
	bool isInvertY_ = false;		// 上下を反対にするか
	float backLimitZ_ = 13.0f;		// カメラが入ってよい奥の限界（m。奥のテレビにめり込まないように、ここで手前へ寄せる）
	float maxShakeAngle_ = 2.5f;	// 揺れの最大の角度（度）
	float maxShakeOffset_ = 0.3f;	// 揺れの最大のずれ（m）
	float shakeFrequency_ = 22.0f;	// 揺れの速さ
	float traumaDecay_ = 1.4f;		// トラウマが減る速さ（/秒）
};
