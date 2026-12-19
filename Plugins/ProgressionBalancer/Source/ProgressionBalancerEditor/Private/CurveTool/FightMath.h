#pragma once

#include "DungeonTypes.h"

namespace FightMath
{
	// The enemy as it appears on this level
	FDungeonEnemy ScaleEnemy(const FDungeonEnemy& Enemy, const FDungeonLevel& Level);

	// Average health lost beating one group
	float GetFightCost(const FDungeonEnemy& Enemy, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence);

	// Average health lost over a whole trip
	float GetTripCost(const FDungeonTuning& Tuning, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence);

	// The costliest fight on this level
	float GetWorstFightCost(const FDungeonTuning& Tuning, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence);
}
