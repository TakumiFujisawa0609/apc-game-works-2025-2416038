#pragma once

#include <array>
#include "Engine/Math/Vector2.h"

// ゲームパッドのスティック
enum class PAD_STICK
{
	LEFT,
	RIGHT,
};

// 入力の管理（Unity の Input 相当）
// キーは DxLib の KEY_INPUT_*、パッドのボタンは XINPUT_BUTTON_* を使う。
// マウスボタンは Unity と同じく 0:左 1:右 2:中。
class Input
{
public:
	/// <summary>
	/// 入力状態を更新する（Application が毎フレーム呼ぶ）
	/// </summary>
	static void Update();

	/// <summary>
	/// キーが押されているか
	/// </summary>
	/// <param name="keyCode">KEY_INPUT_*</param>
	/// <returns>キーが押されているなら true</returns>
	static bool GetKey(int keyCode);

	/// <summary>
	/// キーが押された瞬間か
	/// </summary>
	/// <param name="keyCode">KEY_INPUT_*</param>
	/// <returns>キーが押された瞬間なら true</returns>
	static bool GetKeyDown(int keyCode);

	/// <summary>
	/// キーが離された瞬間か
	/// </summary>
	/// <param name="keyCode">KEY_INPUT_*</param>
	/// <returns>キーが離された瞬間なら true</returns>
	static bool GetKeyUp(int keyCode);

	/// <summary>
	/// キーが押された瞬間か（ImGui によるブロックを無視する。デバッグ用のキーに使う）
	/// </summary>
	/// <param name="keyCode">KEY_INPUT_*</param>
	/// <returns>キーが押された瞬間なら true</returns>
	static bool GetKeyDownIgnoreBlock(int keyCode);

	/// <summary>
	/// マウスボタンが押されているか
	/// </summary>
	/// <param name="button">0:左 1:右 2:中</param>
	/// <returns>マウスボタンが押されているなら true</returns>
	static bool GetMouseButton(int button);

	/// <summary>
	/// マウスボタンが押された瞬間か
	/// </summary>
	/// <param name="button">0:左 1:右 2:中</param>
	/// <returns>マウスボタンが押された瞬間なら true</returns>
	static bool GetMouseButtonDown(int button);

	/// <summary>
	/// マウスボタンが離された瞬間か
	/// </summary>
	/// <param name="button">0:左 1:右 2:中</param>
	/// <returns>マウスボタンが離された瞬間なら true</returns>
	static bool GetMouseButtonUp(int button);

	/// <summary>
	/// マウスの位置（クライアント座標）
	/// </summary>
	/// <returns>マウスの位置（クライアント座標）</returns>
	static Vector2 GetMousePosition();

	/// <summary>
	/// 前フレームからのマウスの移動量（ピクセル）
	/// </summary>
	/// <returns>前フレームからのマウスの移動量（ピクセル）</returns>
	static Vector2 GetMouseDelta();

	/// <summary>
	/// ホイールの回転量（奥に回すと正）
	/// </summary>
	/// <returns>ホイールの回転量（奥に回すと正）</returns>
	static float GetMouseScroll();

	/// <summary>
	/// パッド（1P）がつながっているか
	/// </summary>
	/// <returns>パッド（1P）がつながっているなら true</returns>
	static bool IsPadConnected();

	/// <summary>
	/// スティックの傾き（-1〜1、デッドゾーン適用済み、上が +Y）
	/// </summary>
	/// <param name="stick">どちらのスティックか</param>
	/// <returns>スティックの傾き（-1〜1、デッドゾーン適用済み、上が +Y）</returns>
	static Vector2 GetPadStick(PAD_STICK stick);

	/// <summary>
	/// パッドのボタンが押されているか
	/// </summary>
	/// <param name="button">XINPUT_BUTTON_*</param>
	/// <returns>パッドのボタンが押されているなら true</returns>
	static bool GetPadButton(int button);

	/// <summary>
	/// パッドのボタンが押された瞬間か
	/// </summary>
	/// <param name="button">XINPUT_BUTTON_*</param>
	/// <returns>パッドのボタンが押された瞬間なら true</returns>
	static bool GetPadButtonDown(int button);

	/// <summary>
	/// このフレームに押されたキーを 1 つ探す（キーコンフィグで「押したキーを割り当てる」とき用）
	/// </summary>
	/// <param name="outKeyCode">押されたキー（KEY_INPUT_*）</param>
	/// <returns>見つかれば true</returns>
	static bool TryGetPressedKey(int& outKeyCode);

	/// <summary>
	/// このフレームに押されたパッドのボタンを 1 つ探す（キーコンフィグ用）
	/// </summary>
	/// <param name="outButton">押されたボタン（XINPUT_BUTTON_*）</param>
	/// <returns>見つかれば true</returns>
	static bool TryGetPressedPadButton(int& outButton);

	/// <summary>
	/// キーボード入力をブロックする（ImGui が使っている間など）
	/// </summary>
	/// <param name="isBlocked">ブロックするか</param>
	static void SetKeyboardBlocked(bool isBlocked);

	/// <summary>
	/// マウス入力をブロックする（ImGui が使っている間など）
	/// </summary>
	/// <param name="isBlocked">ブロックするか</param>
	static void SetMouseBlocked(bool isBlocked);

	/// <summary>
	/// キーボードがブロックされているか
	/// </summary>
	/// <returns>キーボードがブロックされているなら true</returns>
	static bool IsKeyboardBlocked();

	/// <summary>
	/// マウスがブロックされているか
	/// </summary>
	/// <returns>マウスがブロックされているなら true</returns>
	static bool IsMouseBlocked();

	/// <summary>
	/// 次の Update でのマウス移動量を 0 にする（カーソルロックの切り替え時に使う）
	/// </summary>
	static void ResetMouseDelta();

private:
	static constexpr int KEY_COUNT = 256;
	static constexpr int MOUSE_BUTTON_COUNT = 3;
	static constexpr int PAD_BUTTON_COUNT = 16;
	static constexpr float STICK_DEAD_ZONE = 0.2f;

	/// <summary>
	/// スティックの生の値をデッドゾーン込みで -1〜1 にする
	/// </summary>
	/// <param name="rawX">横軸の生の値</param>
	/// <param name="rawY">縦軸の生の値</param>
	/// <returns>デッドゾーンを除いた値（-1〜1）</returns>
	static Vector2 ApplyDeadZone(short rawX, short rawY);

	static std::array<char, KEY_COUNT> currentKeys_;
	static std::array<char, KEY_COUNT> previousKeys_;
	static std::array<bool, MOUSE_BUTTON_COUNT> currentMouse_;
	static std::array<bool, MOUSE_BUTTON_COUNT> previousMouse_;
	static std::array<bool, PAD_BUTTON_COUNT> currentPad_;
	static std::array<bool, PAD_BUTTON_COUNT> previousPad_;
	static Vector2 mousePosition_;
	static Vector2 mouseDelta_;
	static float mouseScroll_;
	static Vector2 leftStick_;
	static Vector2 rightStick_;
	static bool isPadConnected_;
	static bool isKeyboardBlocked_;
	static bool isMouseBlocked_;
	static bool isMouseDeltaReset_;
};
