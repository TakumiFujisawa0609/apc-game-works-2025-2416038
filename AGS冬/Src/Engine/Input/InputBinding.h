#pragma once

#include <string>

// 入力の機器
enum class INPUT_DEVICE
{
	KEYBOARD,	// キーボード（KEY_INPUT_*）
	GAMEPAD,	// ゲームパッド（XINPUT_BUTTON_*）
	COUNT,		// 種類の数
};

// 割り当てなしを表す番号
constexpr int UNBOUND_INPUT = -1;

// 入力の名前（キーコンフィグの画面に出すため）
namespace InputBinding
{
	/// <summary>
	/// キー・ボタンの表示名を求める
	/// </summary>
	/// <param name="device">機器</param>
	/// <param name="code">KEY_INPUT_* か XINPUT_BUTTON_*</param>
	/// <returns>表示名（割り当てなしなら「なし」）</returns>
	std::string GetDisplayName(INPUT_DEVICE device, int code);

	/// <summary>
	/// 機器の名前（JSON のキーに使う）
	/// </summary>
	/// <param name="device">機器</param>
	/// <returns>名前</returns>
	const char* GetDeviceName(INPUT_DEVICE device);
}
