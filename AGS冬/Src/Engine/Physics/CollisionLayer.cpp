#include "Engine/Physics/CollisionLayer.h"

#include <array>

namespace CollisionLayer
{
	namespace
	{
		/// <summary>
		/// レイヤー名（関数内 static にして、初期化の順番の問題を避ける）
		/// </summary>
		/// <returns>レイヤー名（関数内 static にして、初期化の順番の問題を避ける）</returns>
		std::array<std::string, LAYER_COUNT>& GetNames()
		{
			static std::array<std::string, LAYER_COUNT> names = []()
			{
				std::array<std::string, LAYER_COUNT> result;
				result[DEFAULT] = "Default";
				result[IGNORE_RAYCAST] = "Ignore Raycast";
				return result;
			}();
			return names;
		}

		/// <summary>
		/// レイヤーごとに、当たる相手のマスク（最初は全部当たる）
		/// </summary>
		/// <returns>レイヤーごとに、当たる相手のマスク（最初は全部当たる）</returns>
		std::array<unsigned int, LAYER_COUNT>& GetMatrix()
		{
			static std::array<unsigned int, LAYER_COUNT> matrix = []()
			{
				std::array<unsigned int, LAYER_COUNT> result;
				result.fill(ALL);
				return result;
			}();
			return matrix;
		}

		bool IsValid(int layer)
		{
			return layer >= 0 && layer < LAYER_COUNT;
		}
	}

	unsigned int ToMask(int layer)
	{
		return IsValid(layer) ? (1u << layer) : 0u;
	}

	void SetName(int layer, const std::string& name)
	{
		if (IsValid(layer))
		{
			GetNames()[layer] = name;
		}
	}

	const std::string& GetName(int layer)
	{
		static const std::string EMPTY;
		return IsValid(layer) ? GetNames()[layer] : EMPTY;
	}

	void SetCollision(int layerA, int layerB, bool canCollide)
	{
		if (!IsValid(layerA) || !IsValid(layerB))
		{
			return;
		}
		auto& matrix = GetMatrix();
		if (canCollide)
		{
			matrix[layerA] |= ToMask(layerB);
			matrix[layerB] |= ToMask(layerA);
		}
		else
		{
			matrix[layerA] &= ~ToMask(layerB);
			matrix[layerB] &= ~ToMask(layerA);
		}
	}

	bool CanCollide(int layerA, int layerB)
	{
		if (!IsValid(layerA) || !IsValid(layerB))
		{
			return false;
		}
		return (GetMatrix()[layerA] & ToMask(layerB)) != 0;
	}
}
