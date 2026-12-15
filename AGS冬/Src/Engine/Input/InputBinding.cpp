#include "Engine/Input/InputBinding.h"

#include <DxLib.h>

namespace
{
	// キーの表示名（よく使うものだけ。無いものは番号で出す）
	struct KeyName
	{
		int code;			// KEY_INPUT_*
		const char* name;	// 表示名
	};

	const KeyName KEY_NAMES[] =
	{
		{ KEY_INPUT_A, "A" }, { KEY_INPUT_B, "B" }, { KEY_INPUT_C, "C" }, { KEY_INPUT_D, "D" }, { KEY_INPUT_E, "E" },
		{ KEY_INPUT_F, "F" }, { KEY_INPUT_G, "G" }, { KEY_INPUT_H, "H" }, { KEY_INPUT_I, "I" }, { KEY_INPUT_J, "J" },
		{ KEY_INPUT_K, "K" }, { KEY_INPUT_L, "L" }, { KEY_INPUT_M, "M" }, { KEY_INPUT_N, "N" }, { KEY_INPUT_O, "O" },
		{ KEY_INPUT_P, "P" }, { KEY_INPUT_Q, "Q" }, { KEY_INPUT_R, "R" }, { KEY_INPUT_S, "S" }, { KEY_INPUT_T, "T" },
		{ KEY_INPUT_U, "U" }, { KEY_INPUT_V, "V" }, { KEY_INPUT_W, "W" }, { KEY_INPUT_X, "X" }, { KEY_INPUT_Y, "Y" },
		{ KEY_INPUT_Z, "Z" },
		{ KEY_INPUT_0, "0" }, { KEY_INPUT_1, "1" }, { KEY_INPUT_2, "2" }, { KEY_INPUT_3, "3" }, { KEY_INPUT_4, "4" },
		{ KEY_INPUT_5, "5" }, { KEY_INPUT_6, "6" }, { KEY_INPUT_7, "7" }, { KEY_INPUT_8, "8" }, { KEY_INPUT_9, "9" },
		{ KEY_INPUT_F1, "F1" }, { KEY_INPUT_F2, "F2" }, { KEY_INPUT_F3, "F3" }, { KEY_INPUT_F4, "F4" },
		{ KEY_INPUT_F5, "F5" }, { KEY_INPUT_F6, "F6" }, { KEY_INPUT_F7, "F7" }, { KEY_INPUT_F8, "F8" },
		{ KEY_INPUT_F9, "F9" }, { KEY_INPUT_F10, "F10" }, { KEY_INPUT_F11, "F11" }, { KEY_INPUT_F12, "F12" },
		{ KEY_INPUT_SPACE, "Space" }, { KEY_INPUT_RETURN, "Enter" }, { KEY_INPUT_ESCAPE, "Esc" },
		{ KEY_INPUT_TAB, "Tab" }, { KEY_INPUT_BACK, "BackSpace" }, { KEY_INPUT_CAPSLOCK, "CapsLock" },
		{ KEY_INPUT_LSHIFT, "左Shift" }, { KEY_INPUT_RSHIFT, "右Shift" },
		{ KEY_INPUT_LCONTROL, "左Ctrl" }, { KEY_INPUT_RCONTROL, "右Ctrl" },
		{ KEY_INPUT_LALT, "左Alt" }, { KEY_INPUT_RALT, "右Alt" },
		{ KEY_INPUT_UP, "↑" }, { KEY_INPUT_DOWN, "↓" }, { KEY_INPUT_LEFT, "←" }, { KEY_INPUT_RIGHT, "→" },
		{ KEY_INPUT_INSERT, "Insert" }, { KEY_INPUT_DELETE, "Delete" }, { KEY_INPUT_HOME, "Home" }, { KEY_INPUT_END, "End" },
		{ KEY_INPUT_PGUP, "PageUp" }, { KEY_INPUT_PGDN, "PageDown" },
		{ KEY_INPUT_MINUS, "-" }, { KEY_INPUT_PREVTRACK, "^" }, { KEY_INPUT_YEN, "\\" }, { KEY_INPUT_AT, "@" },
		{ KEY_INPUT_LBRACKET, "[" }, { KEY_INPUT_RBRACKET, "]" }, { KEY_INPUT_SEMICOLON, ";" }, { KEY_INPUT_COLON, ":" },
		{ KEY_INPUT_COMMA, "," }, { KEY_INPUT_PERIOD, "." }, { KEY_INPUT_SLASH, "/" }, { KEY_INPUT_BACKSLASH, "_" },
		{ KEY_INPUT_NUMPAD0, "テンキー0" }, { KEY_INPUT_NUMPAD1, "テンキー1" }, { KEY_INPUT_NUMPAD2, "テンキー2" },
		{ KEY_INPUT_NUMPAD3, "テンキー3" }, { KEY_INPUT_NUMPAD4, "テンキー4" }, { KEY_INPUT_NUMPAD5, "テンキー5" },
		{ KEY_INPUT_NUMPAD6, "テンキー6" }, { KEY_INPUT_NUMPAD7, "テンキー7" }, { KEY_INPUT_NUMPAD8, "テンキー8" },
		{ KEY_INPUT_NUMPAD9, "テンキー9" }, { KEY_INPUT_NUMPADENTER, "テンキーEnter" },
	};

	/// <summary>
	/// パッドのボタンの表示名を求める
	/// </summary>
	/// <param name="button">XINPUT_BUTTON_*</param>
	/// <returns>表示名（知らないボタンなら nullptr）</returns>
	const char* GetPadButtonName(int button)
	{
		switch (button)
		{
		case XINPUT_BUTTON_DPAD_UP: return "十字↑";
		case XINPUT_BUTTON_DPAD_DOWN: return "十字↓";
		case XINPUT_BUTTON_DPAD_LEFT: return "十字←";
		case XINPUT_BUTTON_DPAD_RIGHT: return "十字→";
		case XINPUT_BUTTON_START: return "Start";
		case XINPUT_BUTTON_BACK: return "Back";
		case XINPUT_BUTTON_LEFT_THUMB: return "L スティック押し込み";
		case XINPUT_BUTTON_RIGHT_THUMB: return "R スティック押し込み";
		case XINPUT_BUTTON_LEFT_SHOULDER: return "LB";
		case XINPUT_BUTTON_RIGHT_SHOULDER: return "RB";
		case XINPUT_BUTTON_A: return "A";
		case XINPUT_BUTTON_B: return "B";
		case XINPUT_BUTTON_X: return "X";
		case XINPUT_BUTTON_Y: return "Y";
		default: return nullptr;
		}
	}
}

namespace InputBinding
{
	std::string GetDisplayName(INPUT_DEVICE device, int code)
	{
		if (code == UNBOUND_INPUT)
		{
			return "なし";
		}
		if (device == INPUT_DEVICE::GAMEPAD)
		{
			const char* name = GetPadButtonName(code);
			return name != nullptr ? std::string(name) : "ボタン" + std::to_string(code);
		}
		for (const KeyName& keyName : KEY_NAMES)
		{
			if (keyName.code == code)
			{
				return keyName.name;
			}
		}
		return "キー" + std::to_string(code);
	}

	const char* GetDeviceName(INPUT_DEVICE device)
	{
		return device == INPUT_DEVICE::GAMEPAD ? "gamepad" : "keyboard";
	}
}
