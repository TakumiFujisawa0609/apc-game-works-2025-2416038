#pragma once

#include <array>
#include "Engine/Scene/Component.h"
#include "Game/Player/PlayerController.h"

class Animator;

// 見せたい動き（モデルに入っているクリップのどれを使うか）
enum class PLAYER_MOTION
{
	IDLE,		// 待機
	RUN,		// 走る
	JUMP,		// ジャンプ（上昇）
	FALL,		// 落下
	DEAD,		// やられた
	VICTORY,	// クリア
	COUNT,		// 種類の数
};

// プレイヤーの状態に合わせてアニメーションを切り替える（Unity で Animator Controller のパラメータを流し込む役）
// 「どう動くか（PlayerController）」と「どう見せるか（ここ）」を分けておくと、
// 見た目のモデルやアニメーションを差し替えても操作の処理を触らずに済む。
// 同じ GameObject に PlayerController が必要。見た目のモデル（Animator）は子に置き、コンストラクタで渡す。
//
// 9STEP のネズミ（Mouse.mv1）はクリップがモデルの中に入っている。クリップの名前に
// 「idle」「run」などが含まれていればその名前で、見つからなければ旧版の番号（DEFAULT_CLIP_INDICES）で探す。
class PlayerAnimation : public Component
{
public:
	// 切り替えにかける時間（秒）
	static constexpr float FADE_TIME = 0.15f;

	/// <summary>
	/// 作る
	/// </summary>
	/// <param name="animator">動かす Animator（子の見た目のモデルに付いているもの）</param>
	explicit PlayerAnimation(Animator* animator);

	const char* GetTypeName() const override;
	void Start() override;
	void LateUpdate() override;
	void OnInspectorGUI() override;

	/// <summary>
	/// 状態に関係なく、決めた動きを続けて見せる（やられた・クリアなど）
	/// </summary>
	/// <param name="motion">見せる動き</param>
	void PlayOverride(PLAYER_MOTION motion);

	/// <summary>
	/// PlayOverride をやめて、状態に合わせた動きに戻す
	/// </summary>
	void ClearOverride();

	/// <summary>
	/// PlayOverride で決めた動きを最後まで再生し終えたか（ループする動きは終わらないので false）
	/// </summary>
	/// <returns>再生し終えたなら true（動きのクリップが無いときも true）</returns>
	bool IsOverrideFinished() const;

private:
	// 動きを探すときの名前の一部（小文字）
	static constexpr std::array<const char*, static_cast<int>(PLAYER_MOTION::COUNT)> CLIP_KEYWORDS =
	{
		"idle", "run", "jump", "fall", "dead", "victory",
	};

	// 名前で見つからなかったときに使う、モデルの中のクリップの番号（旧版の 9STEP と同じ並び）
	static constexpr std::array<int, static_cast<int>(PLAYER_MOTION::COUNT)> DEFAULT_CLIP_INDICES =
	{
		2, 4, 3, 1, 0, 5,
	};

	/// <summary>
	/// 動きごとのクリップの番号を探す（Animator がモデルを読み込んだ後に 1 回だけ）
	/// </summary>
	/// <returns>探せたら true（モデルがまだ読み込まれていなければ false）</returns>
	bool ResolveClips();

	/// <summary>
	/// 状態に対応する動き
	/// </summary>
	/// <param name="state">プレイヤーの状態</param>
	/// <returns>動き</returns>
	static PLAYER_MOTION GetMotion(PLAYER_STATE state);

	/// <summary>
	/// 動きがループするか
	/// </summary>
	/// <param name="motion">動き</param>
	/// <returns>ループするなら true</returns>
	static bool IsLoopMotion(PLAYER_MOTION motion);

	Animator* animator_ = nullptr;
	PlayerController* controller_ = nullptr;
	std::array<int, static_cast<int>(PLAYER_MOTION::COUNT)> clipIndices_ = {};
	bool isResolved_ = false;
	PLAYER_MOTION playingMotion_ = PLAYER_MOTION::IDLE;
	bool hasPlayed_ = false;
	bool isOverridden_ = false;
	PLAYER_MOTION overrideMotion_ = PLAYER_MOTION::IDLE;
};
