#pragma once

#include "Engine/Input/InputActionMap.h"
#include "Engine/Math/Vector2.h"

// ゲームの操作（プレイヤーの操作をまとめた窓口）
// 中身は InputActionMap（操作の名前 → キー・ボタン）で、キーコンフィグで割り当てを変えられる。
// PlayerController などは「ジャンプが押されたか」だけを聞き、どのキーかは知らない。
//   移動：WASD / 十字キー + 左スティック（スティックは割り当てを変えない）　視点：右スティック
//   ジャンプ：Space / A
// 9STEP ではダッシュとリスタートは入れない（避け方を「どこに立つか」「いつ跳ぶか」の 2 つに絞るため。
// 走りの速さの差があると、予告を読まずに走って逃げる遊び方が強くなる）。
// ポーズ中は SetEnabled(false) にすると、すべて「押されていない」扱いになる。
// メニューの操作（決定・戻る・ポーズを開く）はここではなく UINavigation が受け持つ（ゲームの操作と混ぜない）。
class GameInput
{
public:
	// 操作の名前（保存するファイルのキーにもなるので、変えると今の設定が読めなくなる）
	static constexpr const char* ACTION_MOVE_FORWARD = "MoveForward";
	static constexpr const char* ACTION_MOVE_BACK = "MoveBack";
	static constexpr const char* ACTION_MOVE_LEFT = "MoveLeft";
	static constexpr const char* ACTION_MOVE_RIGHT = "MoveRight";
	static constexpr const char* ACTION_JUMP = "Jump";

	/// <summary>
	/// 移動の入力（右が +X、前が +Y。長さは 1 以下）
	/// </summary>
	/// <returns>移動の入力</returns>
	static Vector2 GetMove();

	/// <summary>
	/// 視点のパッド入力（右スティック。-1〜1）
	/// </summary>
	/// <returns>視点のパッド入力</returns>
	static Vector2 GetLook();

	/// <summary>
	/// ジャンプが押された瞬間か
	/// </summary>
	/// <returns>押された瞬間なら true</returns>
	static bool IsJumpPressed();

	/// <summary>
	/// ジャンプが押され続けているか
	/// </summary>
	/// <returns>押されていれば true</returns>
	static bool IsJumpHeld();

	/// <summary>
	/// 操作を受け付けるか切り替える（ポーズ中は止める）
	/// </summary>
	/// <param name="isEnabled">受け付けるなら true</param>
	static void SetEnabled(bool isEnabled);

	/// <summary>
	/// 操作を受け付けているか
	/// </summary>
	/// <returns>受け付けていれば true</returns>
	static bool IsEnabled();

	/// <summary>
	/// 操作と割り当ての表（キーコンフィグと保存で使う）
	/// </summary>
	/// <returns>表</returns>
	static InputActionMap& GetActionMap();
};
