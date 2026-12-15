#pragma once

// このゲームで使うレイヤー番号（Engine の CollisionLayer に名前を登録して使う）
namespace GameLayer
{
	constexpr int PLAYER = 8;	// プレイヤー
	constexpr int STAGE = 9;	// 地面・壁などの地形

	/// <summary>
	/// レイヤー名とレイヤー同士の当たり方を登録する（シーンの読み込み時に呼ぶ）
	/// </summary>
	void Setup();

	/// <summary>
	/// カメラのめり込み防止や影のレイで対象にするレイヤー（プレイヤーを除く）
	/// </summary>
	/// <returns>カメラのめり込み防止や影のレイで対象にするレイヤー（プレイヤーを除く）</returns>
	unsigned int GetEnvironmentMask();
}
