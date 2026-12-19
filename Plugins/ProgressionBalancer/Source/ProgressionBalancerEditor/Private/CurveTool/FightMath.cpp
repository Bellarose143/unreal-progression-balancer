#include "FightMath.h"

FDungeonEnemy FightMath::ScaleEnemy(const FDungeonEnemy& Enemy, const FDungeonLevel& Level)
{
	FDungeonEnemy Scaled = Enemy;
	Scaled.Health = FMath::RoundToInt(Enemy.Health * Level.Scale);
	Scaled.Armor = FMath::RoundToInt(Enemy.Armor * Level.Scale);
	Scaled.Hit = FMath::RoundToInt(Enemy.Hit * Level.Scale);

	return Scaled;
}

float FightMath::GetFightCost(const FDungeonEnemy& Enemy, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence)
{
	FDungeonEnemy DungeonEnemy = ScaleEnemy(Enemy, Level);

	int32 DamagePerSwing = FMath::Max(1, Weapon.Damage - DungeonEnemy.Armor);
	int32 SwingsToKill = FMath::DivideAndRoundUp (DungeonEnemy.Health, DamagePerSwing);
	float SecondsPerKill = SwingsToKill / Weapon.SwingsPerSecond;
	const float EnemyCount = static_cast<float>(DungeonEnemy.Count);
	const float AttackerCount = EnemyCount * (EnemyCount + 1.0f) / 2.0f;
	float SecondsOfAttacks = SecondsPerKill * AttackerCount;

	int32 HitCopy = DungeonEnemy.Hit;
	if (Defence != nullptr)
	{
		SecondsOfAttacks = FMath::Max(0.0f, SecondsOfAttacks - Defence->SecondsHeld);
		HitCopy = FMath::Max(1, HitCopy - Defence->HitReduction);
	}

	return SecondsOfAttacks * HitCopy;
}

float FightMath::GetTripCost(const FDungeonTuning& Tuning, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence)
{
	float AverageCost = 0.0f;

	for (TTuple Mix : Level.EnemyMix)
	{
		if (const FDungeonEnemy* Enemy = Tuning.FindEnemy(Mix.Key); Enemy != nullptr)
		{
			AverageCost += GetFightCost(*Enemy, Level, Weapon, Defence) * Mix.Value;
		}
	}

	return AverageCost * Tuning.RoomsPerTrip;
}

float FightMath::GetWorstFightCost(const FDungeonTuning& Tuning, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence)
{
	float WorstCost = 0.0f;

	for (const TPair<FName, float>& Entry : Level.EnemyMix)
	{
		const FDungeonEnemy* Enemy = Tuning.FindEnemy(Entry.Key);
		if (Enemy == nullptr || Entry.Value <= 0.0f) continue;

		WorstCost = FMath::Max(WorstCost, GetFightCost(*Enemy, Level, Weapon, Defence));
	}

	return WorstCost;
}
