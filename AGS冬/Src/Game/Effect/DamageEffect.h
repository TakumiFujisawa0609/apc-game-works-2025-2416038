#pragma once

#include "Engine/Scene/Component.h"

class ThirdPersonCamera;
class ShaderPostEffect;
class Vignette;

// ダメージを受けたときの画面の演出（ヒットストップ・揺れ・色収差・赤いふち）
// メインカメラの GameObject に付ける。Play() を呼ぶだけで全部まとめて鳴らす。
// ヒットストップ：当たった瞬間にほんの少し時間を止めると、「当たった」がはっきり伝わる（格闘ゲームでよく使う手法）。
class DamageEffect : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="camera">揺らすカメラ</param>
	/// <param name="chromaticAberration">色収差（ShaderPostEffect "ChromaticAberration"）</param>
	/// <param name="vignette">画面のふちを暗くする効果</param>
	DamageEffect(ThirdPersonCamera* camera, ShaderPostEffect* chromaticAberration, Vignette* vignette);

	const char* GetTypeName() const override;
	void Awake() override;
	void Update() override;
	void OnDestroy() override;
	void OnInspectorGUI() override;
	bool HasParameters() const override;
	void ToJson(nlohmann::json& json) const override;
	void FromJson(const nlohmann::json& json) override;

	/// <summary>
	/// 演出を鳴らす
	/// </summary>
	/// <param name="strength">強さ（1 でふつう）</param>
	void Play(float strength = 1.0f);

private:
	// 色収差の強さの名前（ChromaticAberrationPS.hlsl）
	static constexpr const char* STRENGTH = "_Strength";

	// ヒットストップ中の時間の速さ
	static constexpr float HIT_STOP_TIME_SCALE = 0.02f;

	ThirdPersonCamera* camera_ = nullptr;
	ShaderPostEffect* chromaticAberration_ = nullptr;
	Vignette* vignette_ = nullptr;

	// 調整用パラメータ
	float hitStopTime_ = 0.09f;				// ヒットストップの時間（秒）
	float trauma_ = 0.6f;					// カメラの揺れ
	float aberrationStrength_ = 0.025f;		// 色収差の最大
	float vignetteIntensity_ = 0.65f;		// 赤いふちの最大
	float fadeTime_ = 0.5f;					// 色が戻るまでの時間（秒）

	float hitStopTimer_ = 0.0f;
	float effect_ = 0.0f;
	float baseVignetteIntensity_ = 0.35f;
	bool isHitStopping_ = false;
};
