#pragma once

#include <string>

// レイヤーと、レイヤー同士の当たる / 当たらない（Unity の Layer と Layer Collision Matrix 相当）
// レイヤー番号は 0〜31。ゲーム固有のレイヤーは Game 側で番号を決めて SetName する。
namespace CollisionLayer
{
	constexpr int LAYER_COUNT = 32;
	constexpr int DEFAULT = 0;
	constexpr int IGNORE_RAYCAST = 2;
	constexpr unsigned int ALL = 0xFFFFFFFFu;

	/// <summary>
	/// レイヤー番号をマスク（ビット）にする
	/// </summary>
	/// <param name="layer">レイヤー番号</param>
	/// <returns>マスク（ビット）</returns>
	unsigned int ToMask(int layer);

	/// <summary>
	/// レイヤーに名前を付ける
	/// </summary>
	/// <param name="layer">レイヤー番号</param>
	/// <param name="name">名前</param>
	void SetName(int layer, const std::string& name);

	/// <summary>
	/// レイヤーの名前（付いていなければ空文字）
	/// </summary>
	/// <param name="layer">レイヤー番号</param>
	/// <returns>レイヤーの名前（付いていなければ空文字）</returns>
	const std::string& GetName(int layer);

	/// <summary>
	/// 2 つのレイヤーが当たるかを設定する
	/// </summary>
	/// <param name="layerA">レイヤー番号1</param>
	/// <param name="layerB">レイヤー番号2</param>
	/// <param name="canCollide">当たるか</param>
	void SetCollision(int layerA, int layerB, bool canCollide);

	/// <summary>
	/// 2 つのレイヤーが当たるか
	/// </summary>
	/// <param name="layerA">レイヤー番号1</param>
	/// <param name="layerB">レイヤー番号2</param>
	/// <returns>2 つのレイヤーが当たるなら true</returns>
	bool CanCollide(int layerA, int layerB);
}
