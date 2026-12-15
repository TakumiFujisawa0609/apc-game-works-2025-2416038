#pragma once

// カーソルのロック状態
enum class CURSOR_LOCK_MODE
{
	NONE,	// 自由に動かせる
	LOCKED,	// 画面中央に固定して非表示（マウスの移動量だけを使う）
};

// マウスカーソルの管理（Unity の Cursor 相当）
class Cursor
{
public:
	/// <summary>
	/// ロック状態を設定する
	/// </summary>
	/// <param name="mode">ロック状態</param>
	static void SetLockState(CURSOR_LOCK_MODE mode);

	/// <summary>
	/// ロック状態を返す
	/// </summary>
	/// <returns>ロック状態</returns>
	static CURSOR_LOCK_MODE GetLockState();

	/// <summary>
	/// ロック中か
	/// </summary>
	/// <returns>ロック中なら true</returns>
	static bool IsLocked();

private:
	static CURSOR_LOCK_MODE lockState_;
};
