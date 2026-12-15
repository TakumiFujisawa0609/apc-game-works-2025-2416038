#include "Engine/Core/Input.h"

#include <DxLib.h>
#include "Engine/Core/Cursor.h"

std::array<char, Input::KEY_COUNT> Input::currentKeys_ = {};
std::array<char, Input::KEY_COUNT> Input::previousKeys_ = {};
std::array<bool, Input::MOUSE_BUTTON_COUNT> Input::currentMouse_ = {};
std::array<bool, Input::MOUSE_BUTTON_COUNT> Input::previousMouse_ = {};
std::array<bool, Input::PAD_BUTTON_COUNT> Input::currentPad_ = {};
std::array<bool, Input::PAD_BUTTON_COUNT> Input::previousPad_ = {};
Vector2 Input::mousePosition_;
Vector2 Input::mouseDelta_;
float Input::mouseScroll_ = 0.0f;
Vector2 Input::leftStick_;
Vector2 Input::rightStick_;
bool Input::isPadConnected_ = false;
bool Input::isKeyboardBlocked_ = false;
bool Input::isMouseBlocked_ = false;
bool Input::isMouseDeltaReset_ = true;

void Input::Update()
{
	// キーボード
	previousKeys_ = currentKeys_;
	GetHitKeyStateAll(currentKeys_.data());

	// マウスボタン
	previousMouse_ = currentMouse_;
	const int mouseState = GetMouseInput();
	currentMouse_[0] = (mouseState & MOUSE_INPUT_LEFT) != 0;
	currentMouse_[1] = (mouseState & MOUSE_INPUT_RIGHT) != 0;
	currentMouse_[2] = (mouseState & MOUSE_INPUT_MIDDLE) != 0;

	// マウスの位置と移動量
	int mouseX = 0;
	int mouseY = 0;
	GetMousePoint(&mouseX, &mouseY);
	const Vector2 newPosition(static_cast<float>(mouseX), static_cast<float>(mouseY));
	const bool isActive = GetWindowActiveFlag() == TRUE;

	if (isMouseDeltaReset_ || !isActive)
	{
		mouseDelta_ = Vector2::ZERO;
		isMouseDeltaReset_ = false;
	}
	else
	{
		mouseDelta_ = newPosition - mousePosition_;
	}
	mousePosition_ = newPosition;

	// ロック中は毎フレーム画面中央に戻す
	if (Cursor::IsLocked() && isActive)
	{
		int screenWidth = 0;
		int screenHeight = 0;
		GetDrawScreenSize(&screenWidth, &screenHeight);
		SetMousePoint(screenWidth / 2, screenHeight / 2);
		mousePosition_ = Vector2(static_cast<float>(screenWidth / 2), static_cast<float>(screenHeight / 2));
	}

	mouseScroll_ = GetMouseWheelRotVolF();

	// パッド（XInput）
	previousPad_ = currentPad_;
	XINPUT_STATE padState = {};
	isPadConnected_ = GetJoypadXInputState(DX_INPUT_PAD1, &padState) == 0;
	if (isPadConnected_)
	{
		for (int i = 0; i < PAD_BUTTON_COUNT; ++i)
		{
			currentPad_[i] = padState.Buttons[i] != 0;
		}
		leftStick_ = ApplyDeadZone(padState.ThumbLX, padState.ThumbLY);
		rightStick_ = ApplyDeadZone(padState.ThumbRX, padState.ThumbRY);
	}
	else
	{
		currentPad_.fill(false);
		leftStick_ = Vector2::ZERO;
		rightStick_ = Vector2::ZERO;
	}
}

bool Input::GetKey(int keyCode)
{
	if (isKeyboardBlocked_ || keyCode < 0 || keyCode >= KEY_COUNT)
	{
		return false;
	}
	return currentKeys_[keyCode] != 0;
}

bool Input::GetKeyDown(int keyCode)
{
	if (isKeyboardBlocked_)
	{
		return false;
	}
	return GetKeyDownIgnoreBlock(keyCode);
}

bool Input::GetKeyUp(int keyCode)
{
	if (isKeyboardBlocked_ || keyCode < 0 || keyCode >= KEY_COUNT)
	{
		return false;
	}
	return currentKeys_[keyCode] == 0 && previousKeys_[keyCode] != 0;
}

bool Input::GetKeyDownIgnoreBlock(int keyCode)
{
	if (keyCode < 0 || keyCode >= KEY_COUNT)
	{
		return false;
	}
	return currentKeys_[keyCode] != 0 && previousKeys_[keyCode] == 0;
}

bool Input::GetMouseButton(int button)
{
	if (isMouseBlocked_ || button < 0 || button >= MOUSE_BUTTON_COUNT)
	{
		return false;
	}
	return currentMouse_[button];
}

bool Input::GetMouseButtonDown(int button)
{
	if (isMouseBlocked_ || button < 0 || button >= MOUSE_BUTTON_COUNT)
	{
		return false;
	}
	return currentMouse_[button] && !previousMouse_[button];
}

bool Input::GetMouseButtonUp(int button)
{
	if (isMouseBlocked_ || button < 0 || button >= MOUSE_BUTTON_COUNT)
	{
		return false;
	}
	return !currentMouse_[button] && previousMouse_[button];
}

Vector2 Input::GetMousePosition()
{
	return mousePosition_;
}

Vector2 Input::GetMouseDelta()
{
	if (isMouseBlocked_)
	{
		return Vector2::ZERO;
	}
	return mouseDelta_;
}

float Input::GetMouseScroll()
{
	if (isMouseBlocked_)
	{
		return 0.0f;
	}
	return mouseScroll_;
}

bool Input::IsPadConnected()
{
	return isPadConnected_;
}

Vector2 Input::GetPadStick(PAD_STICK stick)
{
	return stick == PAD_STICK::LEFT ? leftStick_ : rightStick_;
}

bool Input::GetPadButton(int button)
{
	if (button < 0 || button >= PAD_BUTTON_COUNT)
	{
		return false;
	}
	return currentPad_[button];
}

bool Input::GetPadButtonDown(int button)
{
	if (button < 0 || button >= PAD_BUTTON_COUNT)
	{
		return false;
	}
	return currentPad_[button] && !previousPad_[button];
}

bool Input::TryGetPressedKey(int& outKeyCode)
{
	for (int key = 0; key < KEY_COUNT; ++key)
	{
		if (GetKeyDown(key))
		{
			outKeyCode = key;
			return true;
		}
	}
	return false;
}

bool Input::TryGetPressedPadButton(int& outButton)
{
	for (int button = 0; button < PAD_BUTTON_COUNT; ++button)
	{
		if (GetPadButtonDown(button))
		{
			outButton = button;
			return true;
		}
	}
	return false;
}

void Input::SetKeyboardBlocked(bool isBlocked)
{
	isKeyboardBlocked_ = isBlocked;
}

void Input::SetMouseBlocked(bool isBlocked)
{
	isMouseBlocked_ = isBlocked;
}

bool Input::IsKeyboardBlocked()
{
	return isKeyboardBlocked_;
}

bool Input::IsMouseBlocked()
{
	return isMouseBlocked_;
}

void Input::ResetMouseDelta()
{
	isMouseDeltaReset_ = true;
}

Vector2 Input::ApplyDeadZone(short rawX, short rawY)
{
	const Vector2 value(rawX / 32767.0f, rawY / 32767.0f);
	const float length = value.Magnitude();
	if (length < STICK_DEAD_ZONE)
	{
		return Vector2::ZERO;
	}

	// デッドゾーンの外側を 0〜1 に引き伸ばす
	const float scaled = (length - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE);
	return Vector2::ClampMagnitude(value / length * scaled, 1.0f);
}
