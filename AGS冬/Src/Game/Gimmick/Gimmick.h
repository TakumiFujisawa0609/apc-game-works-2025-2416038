#pragma once

#include "Engine/Math/Vector3.h"
#include "Engine/Scene/Component.h"

class ThirdPersonCamera;
class GameObject;
class MeshRenderer;
class AudioSource;
class CharacterController;
class PanelGrid;
class PlayerHealth;
class GameHud;
class Transform;
class TvScreen;

// ギミックが使う、ゲームの中の物（GimmickSpawner がまとめて渡す）
struct GimmickContext
{
	PanelGrid* grid = nullptr;					// 床（警告の表示・着地先）
	Transform* player = nullptr;				// プレイヤーの位置（足もと）
	CharacterController* playerBody = nullptr;	// プレイヤーの体の大きさ（半径・高さ）
	PlayerHealth* health = nullptr;				// ダメージを与える先
	ThirdPersonCamera* camera = nullptr;				// 画面を揺らす
	AudioSource* sound = nullptr;				// 効果音を鳴らす
	TvScreen* tv = nullptr;						// お題などを映すテレビ
	GameHud* hud = nullptr;						// 画面の真ん中に出す文字
};

// 進む向き（レーザー・光の壁などが床のどちら側から来るか）
// カメラは -Z 側から +Z を向いて見下ろしているので、POSITIVE_Z は「手前から奥へ」進む。
enum class SWEEP_DIRECTION
{
	POSITIVE_X,		// 左から右へ
	NEGATIVE_X,		// 右から左へ
	POSITIVE_Z,		// 手前から奥へ
	NEGATIVE_Z,		// 奥から手前へ
	COUNT,
};

// ギミックの段階（すべてのギミックが「予告 → 発動 → 後片付け」の順に進む）
enum class GIMMICK_PHASE
{
	WARNING,	// 予告（当たらない。床の警告などで「何が・どこに」来るかを見せる）
	ACTIVE,		// 発動（当たる）
	FINISH,		// 後片付け（当たらない。消えていく）
};

// ギミックの基底クラス（1 回出すごとに GameObject を 1 つ作り、終わったら自分で消える）
// Unity なら、プレハブから Instantiate して、終わったら Destroy(gameObject) する MonoBehaviour に当たる。
// 段階の切り替えと時間の管理、プレイヤーとの当たり判定の道具をここにまとめ、派生クラスは見た目と動きだけを書く。
class Gimmick : public Component
{
public:
	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="context">ゲームの中の物</param>
	explicit Gimmick(const GimmickContext& context);

	void Update() override;

	/// <summary>
	/// 今の段階
	/// </summary>
	/// <returns>段階</returns>
	GIMMICK_PHASE GetPhase() const;

	/// <summary>
	/// 途中で止める（クリアしたときなどに、消す前に呼ぶ）。床やテレビを変えたギミックは、ここで元に戻す
	/// </summary>
	virtual void Cancel();

	/// <summary>
	/// そのパネルを使っているか（重りが落ちる・放電するなど。安全なパネルを残すために、GimmickSpawner が調べる）
	/// </summary>
	/// <param name="panelIndex">パネルの番号</param>
	/// <returns>使っていれば true</returns>
	virtual bool UsesPanel(int panelIndex) const;

	/// <summary>
	/// 進む向きを、床の上のベクトルにする
	/// </summary>
	/// <param name="direction">向き</param>
	/// <returns>長さ 1 のベクトル（y は 0）</returns>
	static Vector3 ToVector(SWEEP_DIRECTION direction);

	/// <summary>
	/// 進む向きに対して、横（右手側）のベクトル
	/// </summary>
	/// <param name="direction">向き</param>
	/// <returns>長さ 1 のベクトル（y は 0）</returns>
	static Vector3 ToSideVector(SWEEP_DIRECTION direction);

	/// <summary>
	/// 向きの表示名（ImGui 用）
	/// </summary>
	/// <param name="direction">向き</param>
	/// <returns>表示名</returns>
	static const char* GetDirectionName(SWEEP_DIRECTION direction);

	/// <summary>
	/// 床の端から、ギミックが出てくる位置までの距離（m。床の中心から）
	/// </summary>
	/// <returns>距離</returns>
	static float GetSpawnDistance();

	/// <summary>
	/// モデルを子として作り、決めた大きさに合わせる（モデルの単位が cm か m かを気にしなくてよいように）
	/// 底が親の原点にくるように置く。
	/// </summary>
	/// <param name="parent">親</param>
	/// <param name="name">名前</param>
	/// <param name="modelPath">モデルのパス</param>
	/// <param name="size">横幅（x と z の大きい方。m）</param>
	/// <param name="outHeight">合わせた後の高さ（m）を入れる先</param>
	/// <returns>MeshRenderer（読めなかったら nullptr）</returns>
	static MeshRenderer* CreateFittedModel(GameObject* parent, const char* name, const char* modelPath, float size, float& outHeight);

protected:
	/// <summary>
	/// 予告の間、毎フレーム呼ばれる
	/// </summary>
	/// <param name="progress">予告の進み具合（0〜1）</param>
	/// <param name="deltaTime">経過時間（秒）</param>
	virtual void UpdateWarning(float progress, float deltaTime);

	/// <summary>
	/// 発動した瞬間に 1 回呼ばれる
	/// </summary>
	virtual void OnActivate();

	/// <summary>
	/// 発動している間、毎フレーム呼ばれる。終わったら FinishActive を呼ぶ
	/// </summary>
	/// <param name="time">発動してからの時間（秒）</param>
	/// <param name="deltaTime">経過時間（秒）</param>
	virtual void UpdateActive(float time, float deltaTime);

	/// <summary>
	/// 後片付けの間、毎フレーム呼ばれる
	/// </summary>
	/// <param name="progress">後片付けの進み具合（0〜1。1 になったら消える）</param>
	/// <param name="deltaTime">経過時間（秒）</param>
	virtual void UpdateFinish(float progress, float deltaTime);

	/// <summary>
	/// 予告の長さを決める（派生クラスのコンストラクタで呼ぶ）
	/// </summary>
	/// <param name="warningTime">予告の時間（秒）</param>
	/// <param name="finishTime">後片付けの時間（秒）</param>
	void SetTimes(float warningTime, float finishTime);

	/// <summary>
	/// 発動を終えて、後片付けに移る
	/// </summary>
	void FinishActive();

	/// <summary>
	/// プレイヤーにダメージを与える（無敵の間・やられた後は何もしない）
	/// </summary>
	/// <param name="knockback">吹き飛ばす速さ</param>
	/// <returns>ダメージを与えたら true</returns>
	bool DamagePlayer(const Vector3& knockback);

	/// <summary>
	/// プレイヤーの足もとの位置
	/// </summary>
	/// <returns>位置</returns>
	Vector3 GetPlayerFoot() const;

	/// <summary>
	/// プレイヤーの体の半径（m）
	/// </summary>
	/// <returns>半径</returns>
	float GetPlayerRadius() const;

	/// <summary>
	/// プレイヤーの体の高さ（m）
	/// </summary>
	/// <returns>高さ</returns>
	float GetPlayerHeight() const;

	/// <summary>
	/// 画面を揺らす
	/// </summary>
	/// <param name="trauma">揺れの強さ（0〜1）</param>
	void ShakeCamera(float trauma);

	GimmickContext context_;

private:
	// プレイヤーの体の大きさが分からないときの値（m）
	static constexpr float DEFAULT_PLAYER_RADIUS = 0.35f;
	static constexpr float DEFAULT_PLAYER_HEIGHT = 1.2f;

	// 床の中心から、ギミックが出てくる位置までの距離（m。床の端は 9 m）
	static constexpr float SPAWN_DISTANCE = 11.0f;

	GIMMICK_PHASE phase_ = GIMMICK_PHASE::WARNING;
	float phaseTime_ = 0.0f;
	float warningTime_ = 1.0f;
	float finishTime_ = 0.5f;
	bool isActivated_ = false;
};
