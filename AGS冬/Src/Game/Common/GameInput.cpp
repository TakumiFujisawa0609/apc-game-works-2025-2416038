#include "Game/Common/GameInput.h"

#include <DxLib.h>
#include "Engine/Core/Input.h"

Vector2 GameInput::GetMove()
{
	const InputActionMap& map = GetActionMap();
	if (!map.IsEnabled())
	{
		return Vector2();
	}
	Vector2 move;
	if (map.IsPressed(ACTION_MOVE_RIGHT)) { move.x += 1.0f; }
	if (map.IsPressed(ACTION_MOVE_LEFT)) { move.x -= 1.0f; }
	if (map.IsPressed(ACTION_MOVE_FORWARD)) { move.y += 1.0f; }
	if (map.IsPressed(ACTION_MOVE_BACK)) { move.y -= 1.0f; }

	move += Input::GetPadStick(PAD_STICK::LEFT);
	return Vector2::ClampMagnitude(move, 1.0f);
}

Vector2 GameInput::GetLook()
{
	if (!GetActionMap().IsEnabled())
	{
		return Vector2();
	}
	return Input::GetPadStick(PAD_STICK::RIGHT);
}

bool GameInput::IsJumpPressed()
{
	return GetActionMap().WasPressed(ACTION_JUMP);
}

bool GameInput::IsJumpHeld()
{
	return GetActionMap().IsPressed(ACTION_JUMP);
}

void GameInput::SetEnabled(bool isEnabled)
{
	GetActionMap().SetEnabled(isEnabled);
}

bool GameInput::IsEnabled()
{
	return GetActionMap().IsEnabled();
}

InputActionMap& GameInput::GetActionMap()
{
	// 初めて使うときに操作を登録する（登録した順にキーコンフィグの画面に並ぶ）
	static InputActionMap map = []()
	{
		InputActionMap result("Player");
		result.AddAction(ACTION_MOVE_FORWARD, "前へ移動", KEY_INPUT_W, XINPUT_BUTTON_DPAD_UP);
		result.AddAction(ACTION_MOVE_BACK, "後ろへ移動", KEY_INPUT_S, XINPUT_BUTTON_DPAD_DOWN);
		result.AddAction(ACTION_MOVE_LEFT, "左へ移動", KEY_INPUT_A, XINPUT_BUTTON_DPAD_LEFT);
		result.AddAction(ACTION_MOVE_RIGHT, "右へ移動", KEY_INPUT_D, XINPUT_BUTTON_DPAD_RIGHT);
		result.AddAction(ACTION_JUMP, "ジャンプ", KEY_INPUT_SPACE, XINPUT_BUTTON_A);
		return result;
	}();
	return map;
}
