#include "Game/Common/GameLayer.h"

#include "Engine/Physics/CollisionLayer.h"

namespace GameLayer
{
	void Setup()
	{
		CollisionLayer::SetName(PLAYER, "Player");
		CollisionLayer::SetName(STAGE, "Stage");
	}

	unsigned int GetEnvironmentMask()
	{
		return CollisionLayer::ALL
			& ~CollisionLayer::ToMask(PLAYER)
			& ~CollisionLayer::ToMask(CollisionLayer::IGNORE_RAYCAST);
	}
}
