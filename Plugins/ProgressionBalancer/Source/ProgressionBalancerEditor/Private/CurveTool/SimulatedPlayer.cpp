#include "SimulatedPlayer.h"
#include "FightMath.h"

namespace
{
	// Saving less than this is not worth it
	constexpr float SmallestUsefulSaving = 5.0f;

	// Bell curve around 1, from 0.7 to 1.3
	float RollSkill(FRandomStream& Random)
	{
		const float Distance = FMath::Sqrt(-2.0f * FMath::Loge(1.0f - Random.FRand()));
		const float Angle = 2.0f * UE_PI * Random.FRand();
		const float BellCurve = Distance * FMath::Cos(Angle);

		return FMath::Clamp(1.0f + 0.12f * BellCurve, 0.7f, 1.3f);
	}
}

FSimulatedPlayer::FSimulatedPlayer(const FDungeonTuning& InTuning, const FDungeonPlayerType& InPlayerType, int32 Seed)
	: Tuning(InTuning)
	, PlayerType(InPlayerType)
	, Random(FCrc::MemCrc32(&Seed, sizeof(Seed)))
	, Heals(InTuning.StartingHeals)
	, Materials(InTuning.StartingMaterials)
{
	Skill = RollSkill(Random);

	const EGearFamily WeaponFamilies[] = { EGearFamily::Blade, EGearFamily::Axe, EGearFamily::Hammer };
	FavouriteFamily = WeaponFamilies[Random.RandRange(0, 2)];

	// Tier 0 gear is free
	for (const FDungeonGear& Gear : Tuning.Gear)
	{
		if (Gear.Tier == 0)
		{
			AddGear(Gear);
		}
	}
}

bool FSimulatedPlayer::CanAfford(const TMap<FName, int32>& Cost) const
{
	for (TTuple Entry : Cost)
	{
		if (GetMaterialCount(Entry.Key) < Entry.Value)
		{
			return false;
		}
	}
	return true;
}

FGearKit FSimulatedPlayer::PickBestKitFrom(const FDungeonLevel& Level, const TArray<const FDungeonGear*>& Weapons, const TArray<const FDungeonGear*>& Defences) const
{
	const TArray<const FDungeonGear*> WeaponsToTry = KeepWeaponsThisTypeUses(Weapons);
	FGearKit Best;

	float BestCost = std::numeric_limits<float>::max();
	TArray<const FDungeonGear*> DefenceCopy = Defences;
	DefenceCopy.Add(nullptr);

	for (const FDungeonGear* Weapon : WeaponsToTry)
	{
		for (const FDungeonGear* Defence : DefenceCopy)
		{
			float TripCost = FightMath::GetTripCost(Tuning, Level, *Weapon, Defence);
			if (TripCost < BestCost)
			{
				BestCost = TripCost;
				Best.Weapon = Weapon;
				Best.Defence = Defence;
				Best.TripCost = TripCost;
			}
		}
	}

	return Best;
}

void FSimulatedPlayer::CraftAtCamp(const FDungeonLevel& Level)
{
	while (true)
	{
		const FDungeonGear* BestGear = nullptr;
		int32 Savings = 0;

		for (const FDungeonGear& Gear : Tuning.Gear)
		{
			if (!CanAfford(Gear.Cost))
			{
				continue;
			}

			if (OwnsGear(Gear.Name))
			{
				continue;
			}

			if (float healthSaved = GetHealthSaved(Gear, Level); healthSaved > Savings)
			{
				BestGear = &Gear;
				Savings = healthSaved;
			}
		}

		if (CanAfford(Tuning.BandageCost)
			&& Heals < Tuning.MaxHeals
			&& Tuning.HealAmount > Savings)
		{
			PayFor(Tuning.BandageCost);
			Heals++;
		}
		else if (Savings > SmallestUsefulSaving)
		{
			PayFor(BestGear->Cost);
			if (BestGear->Slot == EGearSlot::Defence)
			{
				OwnedDefences.Add(BestGear);
			}
			else
			{
				OwnedWeapons.Add(BestGear);
			}
		}
		else
		{
			return;
		}
	}
}

ETripResult FSimulatedPlayer::TakeTrip(const FDungeonLevel& Level)
{
	const FGearKit Kit = PickBestKit(Level);
	if (Kit.Weapon == nullptr) return ETripResult::WentHome;

	const float WorstFightCost = FightMath::GetWorstFightCost(Tuning, Level, *Kit.Weapon, Kit.Defence);
	float Health = Tuning.MaxHealth;
	TMap<FName, int32> Bag;
	TArray<const FDungeonGear*> FoundGear;
	bool IsGoingHome = false;

	for (int i = 0; i < Tuning.RoomsPerTrip; ++i)
	{
		Health = UseHeals(Health);
		if (i > 0 && Health < WorstFightCost * Skill * PlayerType.Caution)
		{
			IsGoingHome = true;
			break;
		}

		const FDungeonEnemy* RoomEnemy = PickRandomEnemy(Level);
		if (RoomEnemy == nullptr)
		{
			continue;
		}

		Health -= FightMath::GetFightCost(*RoomEnemy, Level, *Kit.Weapon, Kit.Defence) * Skill * Random.FRandRange(0.75f, 1.25f);
		if (Health <= 0)
		{
			return ETripResult::Died;
		}

		CollectRoomLoot(Level, *RoomEnemy, Bag);
		const FDungeonGear* ChestGear = OpenChest(Level);

		if (ChestGear != nullptr)
		{
			FoundGear.Add(ChestGear);
		}
	}

	BringBagHome(Bag);

	for (const FDungeonGear* Gear : FoundGear)
	{
		if (!OwnsGear(Gear->Name))
		{
			AddGear(*Gear);
		}
	}

	return IsGoingHome ? ETripResult::WentHome : ETripResult::Cleared;
}

float FSimulatedPlayer::GetArrivalChallenge(const FDungeonLevel& Level) const
{
	int32 Health = Tuning.MaxHealth + Tuning.HealAmount * Heals;
	FGearKit BestKit = PickBestKit(Level);

	return BestKit.TripCost / Health;
}

TArray<const FDungeonGear*> FSimulatedPlayer::KeepWeaponsThisTypeUses(const TArray<const FDungeonGear*>& Weapons) const
{
	if (PlayerType.GearChoice == EGearChoice::LowestCost || Weapons.IsEmpty()) return Weapons;

	TArray<const FDungeonGear*> KeptWeapons;

	if (PlayerType.GearChoice == EGearChoice::HighestPower)
	{
		const FDungeonGear* Strongest = nullptr;

		for (const FDungeonGear* Weapon : Weapons)
		{
			if (Strongest == nullptr || Weapon->GetPower() > Strongest->GetPower())
			{
				Strongest = Weapon;
			}
		}

		KeptWeapons.Add(Strongest);

		return KeptWeapons;
	}

	for (const FDungeonGear* Weapon : Weapons)
	{
		if (Weapon->Family == FavouriteFamily)
		{
			KeptWeapons.Add(Weapon);
		}
	}

	if (KeptWeapons.IsEmpty())
	{
		KeptWeapons.Add(OwnedWeapons[0]);
	}

	return KeptWeapons;
}

bool FSimulatedPlayer::WantsItAnyway(const FDungeonGear& Gear) const
{
	if (PlayerType.GearChoice != EGearChoice::HighestPower)
	{
		return false;
	}

	if (Gear.Slot != EGearSlot::Weapon)
	{
		return false;
	}

	for (const FDungeonGear* Weapon : OwnedWeapons)
	{
		if (Weapon->GetPower() >= Gear.GetPower())
		{
			return false;
		}
	}

	return true;
}

const FDungeonGear* FSimulatedPlayer::OpenChest(const FDungeonLevel& Level)
{
	if (Tuning.ChestChance <= 0.0f || Random.FRand() >= Tuning.ChestChance) return nullptr;

	TArray<const FDungeonGear*> PossibleGear;

	for (const FDungeonGear& Gear : Tuning.Gear)
	{
		if (Gear.Tier == Level.GearTier)
		{
			PossibleGear.Add(&Gear);
		}
	}

	if (PossibleGear.IsEmpty()) return nullptr;

	const int32 PickedIndex = Random.RandRange(0, PossibleGear.Num() - 1);

	return PossibleGear[PickedIndex];
}

FGearKit FSimulatedPlayer::PickBestKit(const FDungeonLevel& Level) const
{
	return PickBestKitFrom(Level, OwnedWeapons, OwnedDefences);
}

float FSimulatedPlayer::GetHealthSaved(const FDungeonGear& Gear, const FDungeonLevel& Level) const
{
	if (WantsItAnyway(Gear)) return 1000.0f + Gear.GetPower();

	TArray<const FDungeonGear*> Weapons = OwnedWeapons;
	TArray<const FDungeonGear*> Defences = OwnedDefences;

	if (Gear.Slot == EGearSlot::Weapon)
	{
		Weapons.Add(&Gear);
	}
	else
	{
		Defences.Add(&Gear);
	}

	const float CostNow = PickBestKit(Level).TripCost;
	const float CostWithGear = PickBestKitFrom(Level, Weapons, Defences).TripCost;

	return CostNow - CostWithGear;
}

int32 FSimulatedPlayer::GetMaterialCount(FName Material) const
{
	return Materials.FindRef(Material);
}

bool FSimulatedPlayer::OwnsGear(FName GearName) const
{
	for (const FDungeonGear* Weapon : OwnedWeapons)
	{
		if (Weapon->Name == GearName) return true;
	}

	for (const FDungeonGear* Defence : OwnedDefences)
	{
		if (Defence->Name == GearName) return true;
	}

	return false;
}

void FSimulatedPlayer::PayFor(const TMap<FName, int32>& Cost)
{
	for (const TPair<FName, int32>& Entry : Cost)
	{
		Materials.FindOrAdd(Entry.Key) -= Entry.Value;
	}
}

void FSimulatedPlayer::AddGear(const FDungeonGear& Gear)
{
	if (Gear.Slot == EGearSlot::Weapon)
	{
		OwnedWeapons.Add(&Gear);
	}
	else
	{
		OwnedDefences.Add(&Gear);
	}
}

float FSimulatedPlayer::UseHeals(float Health)
{
	// Only when none of it is wasted
	while (Heals > 0 && Health <= Tuning.MaxHealth - Tuning.HealAmount)
	{
		Heals -= 1;
		Health += Tuning.HealAmount;
	}

	return Health;
}

const FDungeonEnemy* FSimulatedPlayer::PickRandomEnemy(const FDungeonLevel& Level)
{
	float Roll = Random.FRand();
	const FDungeonEnemy* Picked = nullptr;

	for (const TPair<FName, float>& Entry : Level.EnemyMix)
	{
		if (Entry.Value <= 0.0f) continue;

		Picked = Tuning.FindEnemy(Entry.Key);
		Roll -= Entry.Value;

		if (Roll < 0.0f) break;
	}

	return Picked;
}

void FSimulatedPlayer::CollectRoomLoot(const FDungeonLevel& Level, const FDungeonEnemy& Enemy, TMap<FName, int32>& Bag)
{
	Bag.FindOrAdd(Enemy.DropMaterial) += Enemy.DropAmount;

	// 0.6 iron means a 60% chance of 1
	for (const TPair<FName, float>& Entry : Level.FoundPerRoom)
	{
		const int32 WholeAmount = FMath::FloorToInt(Entry.Value);
		const bool bFoundExtra = Random.FRand() < Entry.Value - WholeAmount;
		Bag.FindOrAdd(Entry.Key) += bFoundExtra ? WholeAmount + 1 : WholeAmount;
	}

	if (Random.FRand() < Tuning.AppleChance)
	{
		Heals = FMath::Min(Tuning.MaxHeals, Heals + 1);
	}
}

void FSimulatedPlayer::BringBagHome(const TMap<FName, int32>& Bag)
{
	for (const TPair<FName, int32>& Entry : Bag)
	{
		Materials.FindOrAdd(Entry.Key) += Entry.Value;
	}
}
