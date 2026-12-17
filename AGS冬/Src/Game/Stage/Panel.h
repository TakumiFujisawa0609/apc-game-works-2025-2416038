#pragma once

#include "Engine/Math/Color.h"
#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class BoxCollider;
class Material;
class PrimitiveRenderer;

// パネルの状態
enum class PANEL_STATE
{
	ACTIVE,		// 乗れる
	DROPPING,	// 電源が落ちて下へ落ちている途中（乗れない）
	DROPPED,	// 落ちきって消えている（乗れない）
	RISING,		// 下から戻ってくる途中（乗れない）
};

// 液晶パネル 1 枚（床の 1 マス）
// 見た目（LcdPanel シェーダーの値）と、乗れるかどうか（コライダ）をまとめて受け持つ。
// ギミックは「警告を出す」「映像を映す」「落とす」などを頼むだけで、シェーダーの値は直接触らない
// （見た目の作りを変えてもギミックの処理を直さずに済むように）。
class Panel : public Component
{
public:
	// パネルのシェーダー（Src/Game/Shader/LcdPanelPS.hlsl）
	static constexpr const char* SHADER_NAME = "LcdPanel";

	// 落ちる・戻るのにかける時間（秒。クイズが戻り終わるのを待つのにも使う）
	static constexpr float DROP_TIME = 0.9f;
	static constexpr float RISE_TIME = 0.8f;

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="index">番号（0〜8。左手前が 0、右奥が 8）</param>
	explicit Panel(int index);

	const char* GetTypeName() const override;
	void Awake() override;
	void Start() override;
	void Update() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 番号（0〜8）
	/// </summary>
	/// <returns>番号</returns>
	int GetIndex() const;

	/// <summary>
	/// 今の状態
	/// </summary>
	/// <returns>状態</returns>
	PANEL_STATE GetState() const;

	/// <summary>
	/// 乗れるか（落ちていないか）
	/// </summary>
	/// <returns>乗れるなら true</returns>
	bool IsSolid() const;

	/// <summary>
	/// 上面の中心の位置（ワールド）。落ちている途中でも元の高さを返す
	/// </summary>
	/// <returns>上面の中心の位置</returns>
	Vector3 GetTopCenter() const;

	/// <summary>
	/// 警告を出す（縞模様を点滅させる）
	/// </summary>
	/// <param name="color">警告の色</param>
	/// <param name="duration">出しておく時間（秒）。最後に近づくほど点滅が速くなる</param>
	void ShowWarning(const Color& color, float duration);

	/// <summary>
	/// 警告が出ているか
	/// </summary>
	/// <returns>出ていれば true</returns>
	bool IsWarning() const;

	/// <summary>
	/// 警告を消す
	/// </summary>
	void ClearWarning();

	/// <summary>
	/// 映像（画像）を映す
	/// </summary>
	/// <param name="textureHandle">画像（Resources::LoadTexture の戻り値）</param>
	/// <param name="fadeTime">切り替えにかける時間（秒）</param>
	void ShowContent(int textureHandle, float fadeTime);

	/// <summary>
	/// 映像を消して、いつもの模様に戻す
	/// </summary>
	/// <param name="fadeTime">切り替えにかける時間（秒）</param>
	void HideContent(float fadeTime);

	/// <summary>
	/// 一瞬光らせる（当たった・放電した など）
	/// </summary>
	/// <param name="color">色</param>
	/// <param name="duration">消えるまでの時間（秒）</param>
	void Flash(const Color& color, float duration);

	/// <summary>
	/// 電源を落として、下へ落とす（乗っているプレイヤーも落ちる）
	/// </summary>
	void Drop();

	/// <summary>
	/// 落ちたパネルを元の位置へ戻す
	/// </summary>
	void Restore();

	/// <summary>
	/// 映像を乱れさせる強さを設定する（停電・ゲームオーバーの演出）
	/// </summary>
	/// <param name="glitch">強さ（0〜1）</param>
	void SetGlitch(float glitch);

	/// <summary>
	/// 物が当たった衝撃で、映像を一瞬乱れさせて光らせる（重りの着地など。乱れは時間とともに消える）
	/// </summary>
	/// <param name="strength">強さ（0〜1）</param>
	void Impact(float strength);

	/// <summary>
	/// パネル全体で共通の見た目を設定する（PanelGrid が毎フレーム入れる）
	/// </summary>
	/// <param name="idleColorA">待機中の模様の色 1</param>
	/// <param name="idleColorB">待機中の模様の色 2</param>
	/// <param name="brightness">明るさ</param>
	/// <param name="pixelCount">1 枚の画素の数（縦横）</param>
	/// <param name="danger">危険の色合い（0〜1）</param>
	void SetAppearance(const Color& idleColorA, const Color& idleColorB, float brightness, float pixelCount, float danger);

private:
	// 電源が落ちる（画面が閉じる）のにかける時間（秒）
	static constexpr float POWER_OFF_TIME = 0.25f;

	// 落ちる深さ（m）
	static constexpr float DROP_DEPTH = 14.0f;

	// 警告の点滅の速さ（回/秒。始め → 終わり）
	static constexpr float WARNING_BLINK_START = 2.0f;
	static constexpr float WARNING_BLINK_END = 9.0f;

	// 衝撃の乱れが消える速さ（/秒）と、光る時間（秒）
	static constexpr float IMPACT_GLITCH_DECAY = 2.5f;
	static constexpr float IMPACT_FLASH_TIME = 0.25f;

	/// <summary>
	/// 落ちる・戻る動きを進める
	/// </summary>
	/// <param name="deltaTime">経過時間（秒）</param>
	void UpdateMovement(float deltaTime);

	/// <summary>
	/// シェーダーに値を入れる
	/// </summary>
	void ApplyMaterial();

	int index_ = 0;
	PANEL_STATE state_ = PANEL_STATE::ACTIVE;
	float stateTimer_ = 0.0f;
	Vector3 homePosition_;

	PrimitiveRenderer* renderer_ = nullptr;
	BoxCollider* collider_ = nullptr;

	// 見た目の今の値
	float power_ = 1.0f;
	float warningTime_ = 0.0f;			// 警告の残り時間（秒）
	float warningDuration_ = 0.0f;		// 警告を出した時間（秒）
	float warningPhase_ = 0.0f;			// 点滅の位相（0〜1）
	Color warningColor_ = Color(1.0f, 0.25f, 0.1f);
	float content_ = 0.0f;
	float contentTarget_ = 0.0f;
	float contentSpeed_ = 1.0f;
	float flash_ = 0.0f;
	float flashSpeed_ = 1.0f;
	Color flashColor_ = Color::WHITE;
	float glitch_ = 0.0f;
	float impactGlitch_ = 0.0f;			// 衝撃の乱れ（すぐ消える）
	float seed_ = 0.0f;
};
