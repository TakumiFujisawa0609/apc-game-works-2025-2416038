#pragma once

// CharacterController::Move の結果、どこにぶつかったか（Unity の CollisionFlags 相当）
// ビットを OR で組み合わせて使う。
namespace CollisionFlags
{
	constexpr unsigned int NONE = 0;
	constexpr unsigned int SIDES = 1 << 0;	// 横（壁）
	constexpr unsigned int ABOVE = 1 << 1;	// 上（天井）
	constexpr unsigned int BELOW = 1 << 2;	// 下（地面）
}
