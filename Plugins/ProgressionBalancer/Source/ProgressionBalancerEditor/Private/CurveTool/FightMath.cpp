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
	const FDungeonEnemy ScaledEnemy = ScaleEnemy(Enemy, Level);

	const int32 DamagePerSwing = FMath::Max(1, Weapon.Damage - ScaledEnemy.Armor);
	const int32 SwingsToKill = FMath::DivideAndRoundUp(ScaledEnemy.Health, DamagePerSwing);
	const float SecondsPerKill = SwingsToKill / Weapon.SwingsPerSecond;
	const float EnemyCount = static_cast<float>(ScaledEnemy.Count);
	// Each defeated enemy stops attacking
	const float AttackerCount = EnemyCount * (EnemyCount + 1.0f) / 2.0f;
	float SecondsOfAttacks = SecondsPerKill * AttackerCount;

	int32 EnemyHit = ScaledEnemy.Hit;
	if (Defence != nullptr)
	{
		SecondsOfAttacks = FMath::Max(0.0f, SecondsOfAttacks - Defence->SecondsHeld);
		EnemyHit = FMath::Max(1, EnemyHit - Defence->HitReduction);
	}

	const float FightCost = SecondsOfAttacks * EnemyHit;

	return FightCost;
}

float FightMath::GetTripCost(const FDungeonTuning& Tuning, const FDungeonLevel& Level, const FDungeonGear& Weapon, const FDungeonGear* Defence)
{
	float AverageCost = 0.0f;

	for (const TPair<FName, float>& Entry : Level.EnemyMix)
	{
		const FDungeonEnemy* Enemy = Tuning.FindEnemy(Entry.Key);
		if (Enemy != nullptr)
		{
			const float FightCost = GetFightCost(*Enemy, Level, Weapon, Defence);
			AverageCost += FightCost * Entry.Value;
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
		if (Enemy == nullptr || Entry.Value <= 0.0f)
		{
			continue;
		}

		WorstCost = FMath::Max(WorstCost, GetFightCost(*Enemy, Level, Weapon, Defence));
	}

	return WorstCost;
}
