#pragma once

#include "DungeonTypes.h"

// What a player wears and what a trip costs
struct FGearKit
{
	const FDungeonGear* Weapon = nullptr;
	const FDungeonGear* Defence = nullptr;
	float TripCost = 0.0f;
};

// Points into the tuning, so it must outlive this
class FSimulatedPlayer
{
public:
	FSimulatedPlayer(const FDungeonTuning& InTuning, const FDungeonPlayerType& InPlayerType, int32 Seed);

	// Buys whatever saves the most health
	void CraftAtCamp(const FDungeonLevel& Level);

	ETripResult TakeTrip(const FDungeonLevel& Level);

	// The best kit out of what they own
	FGearKit PickBestKit(const FDungeonLevel& Level) const;

	// Expected trip cost over health brought
	float GetArrivalChallenge(const FDungeonLevel& Level) const;

	bool CanAfford(const TMap<FName, int32>& Cost) const;

	int32 GetMaterialCount(FName Material) const;

	bool OwnsGear(FName GearName) const;

private:
	FGearKit PickBestKitFrom(const FDungeonLevel& Level, const TArray<const FDungeonGear*>& Weapons, const TArray<const FDungeonGear*>& Defences) const;

	// Health saved per trip by owning this
	float GetHealthSaved(const FDungeonGear& Gear, const FDungeonLevel& Level) const;

	// Step 9: types that skip the smart choice
	TArray<const FDungeonGear*> KeepWeaponsThisTypeUses(const TArray<const FDungeonGear*>& Weapons) const;
	bool WantsItAnyway(const FDungeonGear& Gear) const;

	void PayFor(const TMap<FName, int32>& Cost);
	void AddGear(const FDungeonGear& Gear);

	// Small jobs during a trip
	float UseHeals(float Health);
	const FDungeonEnemy* PickRandomEnemy(const FDungeonLevel& Level);
	void CollectRoomLoot(const FDungeonLevel& Level, const FDungeonEnemy& Enemy, TMap<FName, int32>& Bag);
	void BringBagHome(const TMap<FName, int32>& Bag);

	// Step 9: null when there is no chest
	const FDungeonGear* OpenChest(const FDungeonLevel& Level);

	const FDungeonTuning& Tuning;
	FDungeonPlayerType PlayerType;
	FRandomStream Random;

	// Multiplies damage taken, lower is better
	float Skill = 1.0f;

	EGearFamily FavouriteFamily = EGearFamily::None;
	int32 Heals = 0;
	TMap<FName, int32> Materials;
	TArray<const FDungeonGear*> OwnedWeapons;
	TArray<const FDungeonGear*> OwnedDefences;
};
