#include "Engine/Core/Cursor.h"

#include <DxLib.h>
#include "Engine/Core/Input.h"

CURSOR_LOCK_MODE Cursor::lockState_ = CURSOR_LOCK_MODE::NONE;

void Cursor::SetLockState(CURSOR_LOCK_MODE mode)
{
	if (lockState_ == mode)
	{
		return;
	}
	lockState_ = mode;
	SetMouseDispFlag(mode == CURSOR_LOCK_MODE::LOCKED ? FALSE : TRUE);

	// ロックの切り替え直後はカーソルが飛ぶので、移動量を 1 回捨てる
	Input::ResetMouseDelta();
}

CURSOR_LOCK_MODE Cursor::GetLockState()
{
	return lockState_;
}

bool Cursor::IsLocked()
{
	return lockState_ == CURSOR_LOCK_MODE::LOCKED;
}
