#include "Game/UI/ControlsHint.h"

#include <string>
#include "Engine/Input/InputBinding.h"
#include "Engine/UI/Text.h"
#include "Game/Common/GameInput.h"

namespace
{
	/// <summary>
	/// 操作に割り当てたキーの名前
	/// </summary>
	/// <param name="actionName">操作の名前</param>
	/// <returns>キーの名前</returns>
	std::string GetKeyName(const char* actionName)
	{
		return InputBinding::GetDisplayName(INPUT_DEVICE::KEYBOARD, GameInput::GetActionMap().GetBinding(actionName, INPUT_DEVICE::KEYBOARD));
	}
}

ControlsHint::ControlsHint(Text* text)
	: text_(text)
{
}

const char* ControlsHint::GetTypeName() const
{
	return "ControlsHint";
}

void ControlsHint::Update()
{
	if (builtVersion_ != GameInput::GetActionMap().GetVersion())
	{
		Rebuild();
	}
}

void ControlsHint::Rebuild()
{
	builtVersion_ = GameInput::GetActionMap().GetVersion();
	if (text_ == nullptr)
	{
		return;
	}
	const std::string move = GetKeyName(GameInput::ACTION_MOVE_FORWARD) + GetKeyName(GameInput::ACTION_MOVE_LEFT)
		+ GetKeyName(GameInput::ACTION_MOVE_BACK) + GetKeyName(GameInput::ACTION_MOVE_RIGHT);
	text_->SetText(move + ": 移動　マウス: カメラ　"
		+ GetKeyName(GameInput::ACTION_JUMP) + ": ジャンプ　Esc: ポーズ　F3: デバッグ");
}
