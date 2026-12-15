#include "Engine/UI/UINavigation.h"

#include <DxLib.h>
#include "Engine/Core/Input.h"

bool UINavigation::isTriggered_[DIRECTION_COUNT] = {};
float UINavigation::heldTime_[DIRECTION_COUNT] = {};
float UINavigation::repeatTimer_[DIRECTION_COUNT] = {};
bool UINavigation::isSubmit_ = false;
bool UINavigation::isCancel_ = false;
bool UINavigation::isMenu_ = false;
bool UINavigation::isPreviousTab_ = false;
bool UINavigation::isNextTab_ = false;

void UINavigation::Update(float unscaledDeltaTime)
{
	for (int direction = 0; direction < DIRECTION_COUNT; ++direction)
	{
		isTriggered_[direction] = false;
		if (!IsDirectionHeld(direction))
		{
			heldTime_[direction] = 0.0f;
			continue;
		}
		// 押した瞬間に 1 回。押し続けたら REPEAT_DELAY 後から REPEAT_INTERVAL ごとに 1 回
		if (heldTime_[direction] == 0.0f)
		{
			isTriggered_[direction] = true;
			repeatTimer_[direction] = REPEAT_DELAY;
		}
		heldTime_[direction] += unscaledDeltaTime;
		repeatTimer_[direction] -= unscaledDeltaTime;
		if (repeatTimer_[direction] <= 0.0f && heldTime_[direction] > unscaledDeltaTime)
		{
			isTriggered_[direction] = true;
			repeatTimer_[direction] += REPEAT_INTERVAL;
		}
	}

	isSubmit_ = Input::GetKeyDown(KEY_INPUT_RETURN) || Input::GetKeyDown(KEY_INPUT_SPACE) || Input::GetPadButtonDown(XINPUT_BUTTON_A);
	isCancel_ = Input::GetKeyDown(KEY_INPUT_ESCAPE) || Input::GetKeyDown(KEY_INPUT_BACK) || Input::GetPadButtonDown(XINPUT_BUTTON_B);
	isMenu_ = Input::GetKeyDown(KEY_INPUT_ESCAPE) || Input::GetPadButtonDown(XINPUT_BUTTON_START);
	isPreviousTab_ = Input::GetKeyDown(KEY_INPUT_Q) || Input::GetPadButtonDown(XINPUT_BUTTON_LEFT_SHOULDER);
	isNextTab_ = Input::GetKeyDown(KEY_INPUT_E) || Input::GetPadButtonDown(XINPUT_BUTTON_RIGHT_SHOULDER);
}

bool UINavigation::IsUp()
{
	return isTriggered_[DIRECTION_UP];
}

bool UINavigation::IsDown()
{
	return isTriggered_[DIRECTION_DOWN];
}

bool UINavigation::IsLeft()
{
	return isTriggered_[DIRECTION_LEFT];
}

bool UINavigation::IsRight()
{
	return isTriggered_[DIRECTION_RIGHT];
}

bool UINavigation::IsSubmit()
{
	return isSubmit_;
}

bool UINavigation::IsCancel()
{
	return isCancel_;
}

bool UINavigation::IsMenu()
{
	return isMenu_;
}

bool UINavigation::IsPreviousTab()
{
	return isPreviousTab_;
}

bool UINavigation::IsNextTab()
{
	return isNextTab_;
}

void UINavigation::Consume()
{
	for (bool& isTriggered : isTriggered_)
	{
		isTriggered = false;
	}
	isSubmit_ = false;
	isCancel_ = false;
	isMenu_ = false;
	isPreviousTab_ = false;
	isNextTab_ = false;
}

bool UINavigation::IsDirectionHeld(int direction)
{
	const Vector2 stick = Input::GetPadStick(PAD_STICK::LEFT);
	switch (direction)
	{
	case DIRECTION_UP:
		return Input::GetKey(KEY_INPUT_UP) || Input::GetKey(KEY_INPUT_W) || Input::GetPadButton(XINPUT_BUTTON_DPAD_UP) || stick.y > STICK_THRESHOLD;
	case DIRECTION_DOWN:
		return Input::GetKey(KEY_INPUT_DOWN) || Input::GetKey(KEY_INPUT_S) || Input::GetPadButton(XINPUT_BUTTON_DPAD_DOWN) || stick.y < -STICK_THRESHOLD;
	case DIRECTION_LEFT:
		return Input::GetKey(KEY_INPUT_LEFT) || Input::GetKey(KEY_INPUT_A) || Input::GetPadButton(XINPUT_BUTTON_DPAD_LEFT) || stick.x < -STICK_THRESHOLD;
	case DIRECTION_RIGHT:
		return Input::GetKey(KEY_INPUT_RIGHT) || Input::GetKey(KEY_INPUT_D) || Input::GetPadButton(XINPUT_BUTTON_DPAD_RIGHT) || stick.x > STICK_THRESHOLD;
	default:
		return false;
	}
}
