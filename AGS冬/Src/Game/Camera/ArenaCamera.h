#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class Transform;

// 床全体を見せる固定アングルのカメラ（少しだけプレイヤーについていく ＋ 揺れ）
// 9STEP は「どのパネルが危ないか」を読むゲームなので、プレイヤーを追うより床の 9 枚がいつも見えている方が大事。
// そこで向きは固定し、位置だけをプレイヤーの方へ followWeight の割合で寄せる（Cinemachine の Group Target に近い考え方）。
// 揺れは「トラウマ」方式（GDC 2016 "Math for Game Programmers: Juicing Your Cameras With Math"）：
// 当たるたびに trauma を足し、揺れの強さは trauma の 2 乗にする。小さい揺れは控えめに、大きい揺れははっきり出る。
class ArenaCamera : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="target">ついていく相手（プレイヤー。nullptr なら床の中心だけを見る）</param>
	/// <param name="center">床の中心</param>
	ArenaCamera(Transform* target, const Vector3& center);

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void LateUpdate() override;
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
	/// 見る位置（床の中心とプレイヤーの間）
	/// </summary>
	/// <returns>見る位置</returns>
	Vector3 GetFocusPoint() const;

	Transform* target_ = nullptr;
	Vector3 center_;

	// 調整用パラメータ
	float distance_ = 30.0f;		// 見る位置からの距離（m）
	float pitch_ = 45.0f;			// 見下ろす角度（度。奥のテレビも画面に入るように、真上からではなく斜めから見る）
	float lookAhead_ = 2.0f;		// 見る位置を奥へずらす量（m。床を画面の下寄せにし、上にテレビを見せる）
	float followWeight_ = 0.25f;	// プレイヤーに寄せる割合（0：床の中心だけ〜1：プレイヤーだけ）
	float smoothTime_ = 0.35f;		// 寄せるときの遅れ（秒）
	float fieldOfView_ = 42.0f;		// 画角（度）
	float maxShakeAngle_ = 2.5f;	// 揺れの最大の角度（度）
	float maxShakeOffset_ = 0.35f;	// 揺れの最大のずれ（m）
	float shakeFrequency_ = 22.0f;	// 揺れの速さ
	float traumaDecay_ = 1.4f;		// トラウマが減る速さ（/秒）

	Vector3 focus_;
	Vector3 focusVelocity_;
	float trauma_ = 0.0f;
	float shakeTime_ = 0.0f;
};
