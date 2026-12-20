#include "DungeonTypes.h"
#include "ScopedTransaction.h"

DEFINE_LOG_CATEGORY(LogCurveTool);

float FDungeonGear::GetPower() const
{
	return Damage * SwingsPerSecond;
}

const FDungeonEnemy* FDungeonTuning::FindEnemy(FName EnemyName) const
{
	for (const FDungeonEnemy& Enemy : Enemies)
	{
		if (Enemy.Name == EnemyName)
		{
			return &Enemy;
		}
	}

	return nullptr;
}

FString FDungeonTuning::GetValidationError() const
{
	if (PlayerTypes.IsEmpty() || Levels.IsEmpty())
	{
		return TEXT("Add at least one player type and dungeon level.");
	}
	if (MaxHealth <= 0 || HealAmount <= 0 || RoomsPerTrip <= 0 || MaxTrips <= 0 ||
		MaxHeals < 0 || StartingHeals < 0 || StartingHeals > MaxHeals)
	{
		return TEXT("Check health, healing limits and trip limits. Health, heal amount, rooms and trips must be positive.");
	}
	for (const FDungeonEnemy& Enemy : Enemies)
	{
		if (Enemy.Count <= 0 || Enemy.Health <= 0 || Enemy.Hit <= 0 || Enemy.Armor < 0 || Enemy.DropAmount < 0)
		{
			return FString::Printf(TEXT("Check the combat stats and drops for %s."), *Enemy.Name.ToString());
		}
	}
	for (const FDungeonPlayerType& Type : PlayerTypes)
	{
		if (!FMath::IsFinite(Type.Caution) || Type.Caution < 0.0f)
		{
			return FString::Printf(TEXT("Player type %s needs nonnegative caution."), *Type.Name.ToString());
		}
	}
	if (!FMath::IsFinite(MixVariety) || MixVariety < 0.0f || MixVariety > 1.0f ||
		!FMath::IsFinite(ChestChance) || ChestChance < 0.0f || ChestChance > 1.0f ||
		!FMath::IsFinite(AppleChance) || AppleChance < 0.0f || AppleChance > 1.0f)
	{
		return TEXT("World variation and chest and apple chances must be between 0 and 1.");
	}
	bool bHasStartingWeapon = false;
	for (const FDungeonGear& Item : Gear)
	{
		if (Item.Slot == EGearSlot::Weapon)
		{
			if (Item.Damage <= 0 || !FMath::IsFinite(Item.SwingsPerSecond) || Item.SwingsPerSecond <= 0.0f)
			{
				return FString::Printf(TEXT("Weapon %s needs positive damage and swing speed."), *Item.Name.ToString());
			}
			bHasStartingWeapon |= Item.Tier == 0;
		}
		else if (Item.HitReduction < 0 || !FMath::IsFinite(Item.SecondsHeld) || Item.SecondsHeld < 0.0f)
		{
			return FString::Printf(TEXT("Defence %s needs nonnegative reduction and hold time."), *Item.Name.ToString());
		}
		for (const TPair<FName, int32>& Entry : Item.Cost)
		{
			if (Entry.Value < 0)
			{
				return FString::Printf(TEXT("Recipe %s cannot have negative costs."), *Item.Name.ToString());
			}
		}
	}
	if (!bHasStartingWeapon)
	{
		return TEXT("Add a Tier 0 starting weapon so every player has something to equip.");
	}
	for (int32 Index = 0; Index < Levels.Num(); ++Index)
	{
		const FDungeonLevel& Level = Levels[Index];
		if (!FMath::IsFinite(Level.Scale) || Level.Scale <= 0.0f ||
			!FMath::IsFinite(Level.TargetChallenge) || Level.TargetChallenge < 0.0f ||
			!FMath::IsFinite(Level.AllowedDrift) || Level.AllowedDrift < 0.0f)
		{
			return FString::Printf(TEXT("Level %d needs a positive scale and nonnegative target and tolerance."), Index + 1);
		}
		float Total = 0.0f;
		for (const TPair<FName, float>& Entry : Level.EnemyMix)
		{
			if (!FindEnemy(Entry.Key) || !FMath::IsFinite(Entry.Value) || Entry.Value < 0.0f)
			{
				return FString::Printf(TEXT("Level %d has an invalid enemy or chance: %s."), Index + 1, *Entry.Key.ToString());
			}
			Total += Entry.Value;
		}
		if (!FMath::IsNearlyEqual(Total, 1.0f, 0.001f))
		{
			return FString::Printf(TEXT("Level %d enemy chances must add up to 1 (currently %.3f)."), Index + 1, Total);
		}
	}
	return FString();
}

FString FTuningKnob::GetLabel() const
{
	switch (Kind)
	{
	case EKnobKind::EnemyHealth:
		return FString::Printf(TEXT("%s health"), *Target.ToString());
	case EKnobKind::EnemyHit:
		return FString::Printf(TEXT("%s hit"), *Target.ToString());
	case EKnobKind::EnemyDropAmount:
		return FString::Printf(TEXT("%s drop amount"), *Target.ToString());
	case EKnobKind::GearDamage:
		return FString::Printf(TEXT("%s damage"), *Target.ToString());
	case EKnobKind::RecipeCost:
		return FString::Printf(TEXT("%s cost in %s"), *Target.ToString(), *Material.ToString());
	}

	return TEXT("Unknown knob");
}

UDungeonTuningAsset::UDungeonTuningAsset()
{
	Tuning = DungeonSamples::MakeExpandedTuning();
	Knobs = DungeonSamples::MakeExpandedKnobs();
	PlayersPerTry = 500;
	MaxTries = 160;
}

UDungeonTuningAsset* UDungeonTuningAsset::CreateSample(FName Preset)
{
	UDungeonTuningAsset* Asset = NewObject<UDungeonTuningAsset>(GetTransientPackage(), NAME_None, RF_Transactional);
	if (Preset == TEXT("Draft"))
	{
		Asset->Tuning = DungeonSamples::MakeDraftTuning();
		Asset->Knobs = DungeonSamples::MakeDraftKnobs();
		Asset->PlayersPerTry = 1000;
		Asset->MaxTries = 200;
	}
	else if (Preset == TEXT("Benchmark"))
	{
		Asset->Tuning = DungeonSamples::MakeBenchmarkTuning();
		Asset->Knobs = DungeonSamples::MakeBenchmarkKnobs();
		Asset->PlayersPerTry = 1000;
		Asset->MaxTries = 200;
	}
	return Asset;
}

UDungeonTuningAsset* UDungeonTuningAsset::LoadByName(const FString& AssetName)
{
	if (AssetName.Equals(TEXT("Draft"), ESearchCase::IgnoreCase) ||
		AssetName.Equals(TEXT("Benchmark"), ESearchCase::IgnoreCase) ||
		AssetName.Equals(TEXT("Expanded"), ESearchCase::IgnoreCase))
	{
		return CreateSample(FName(*AssetName));
	}

	UDungeonTuningAsset* Asset = LoadObject<UDungeonTuningAsset>(nullptr, *AssetName);
	if (!Asset)
	{
		UE_LOG(LogCurveTool, Warning, TEXT("Use Draft, Benchmark, Expanded, or a full data asset object path."));
	}
	return Asset;
}

void UDungeonTuningAsset::ResetToDraft()
{
	const FScopedTransaction Transaction(NSLOCTEXT("ProgressionBalancer", "ResetDraft", "Reset to Draft sample"));
	Modify();
	Tuning = DungeonSamples::MakeDraftTuning();
	Knobs = DungeonSamples::MakeDraftKnobs();
}

void UDungeonTuningAsset::ResetToRace()
{
	const FScopedTransaction Transaction(NSLOCTEXT("ProgressionBalancer", "ResetRace", "Reset to Benchmark sample"));
	Modify();
	Tuning = DungeonSamples::MakeBenchmarkTuning();
	Knobs = DungeonSamples::MakeBenchmarkKnobs();
}

void UDungeonTuningAsset::ResetToExpanded()
{
	const FScopedTransaction Transaction(NSLOCTEXT("ProgressionBalancer", "ResetExpanded", "Reset to Expanded sample"));
	Modify();
	Tuning = DungeonSamples::MakeExpandedTuning();
	Knobs = DungeonSamples::MakeExpandedKnobs();
}

namespace
{
	FDungeonEnemy MakeEnemy(FName Name, int32 Count, int32 Health, int32 Armor, int32 Hit, FName DropMaterial, int32 DropAmount)
	{
		FDungeonEnemy Enemy;
		Enemy.Name = Name;
		Enemy.Count = Count;
		Enemy.Health = Health;
		Enemy.Armor = Armor;
		Enemy.Hit = Hit;
		Enemy.DropMaterial = DropMaterial;
		Enemy.DropAmount = DropAmount;

		return Enemy;
	}

	FDungeonGear MakeWeapon(FName Name, EGearFamily Family, int32 Tier, int32 Damage, float SwingsPerSecond, const TMap<FName, int32>& Cost)
	{
		FDungeonGear Weapon;
		Weapon.Name = Name;
		Weapon.Slot = EGearSlot::Weapon;
		Weapon.Family = Family;
		Weapon.Tier = Tier;
		Weapon.Damage = Damage;
		Weapon.SwingsPerSecond = SwingsPerSecond;
		Weapon.Cost = Cost;

		return Weapon;
	}

	FDungeonGear MakeDefence(FName Name, EGearFamily Family, int32 Tier, int32 HitReduction, float SecondsHeld, const TMap<FName, int32>& Cost)
	{
		FDungeonGear Defence;
		Defence.Name = Name;
		Defence.Slot = EGearSlot::Defence;
		Defence.Family = Family;
		Defence.Tier = Tier;
		Defence.HitReduction = HitReduction;
		Defence.SecondsHeld = SecondsHeld;
		Defence.Cost = Cost;

		return Defence;
	}

	FDungeonLevel MakeLevel(float Scale, float Rats, float Shellbacks, float Boars, int32 GearTier, const TMap<FName, float>& FoundPerRoom, float TargetChallenge)
	{
		FDungeonLevel Level;
		Level.Scale = Scale;
		Level.EnemyMix = { { TEXT("Rats"), Rats }, { TEXT("Shellback"), Shellbacks }, { TEXT("Boar"), Boars } };
		Level.GearTier = GearTier;
		Level.FoundPerRoom = FoundPerRoom;
		Level.TargetChallenge = TargetChallenge;

		return Level;
	}

	FDungeonPlayerType MakePlayerType(FName Name, EGearChoice GearChoice, float Caution)
	{
		FDungeonPlayerType PlayerType;
		PlayerType.Name = Name;
		PlayerType.GearChoice = GearChoice;
		PlayerType.Caution = Caution;

		return PlayerType;
	}

	FTuningKnob MakeKnob(EKnobKind Kind, FName Target, FName Material, int32 Minimum, int32 Maximum)
	{
		FTuningKnob Knob;
		Knob.Kind = Kind;
		Knob.Target = Target;
		Knob.Material = Material;
		Knob.Minimum = Minimum;
		Knob.Maximum = Maximum;

		return Knob;
	}
}

FDungeonTuning DungeonSamples::MakeDraftTuning()
{
	FDungeonTuning Tuning;

	// Count, health, armor, hit, drop, amount
	Tuning.Enemies.Add(MakeEnemy(TEXT("Rats"), 4, 9, 0, 3, TEXT("Rope"), 2));
	Tuning.Enemies.Add(MakeEnemy(TEXT("Shellback"), 1, 37, 2, 5, TEXT("Plate"), 2));
	Tuning.Enemies.Add(MakeEnemy(TEXT("Boar"), 1, 39, 0, 7, TEXT("Tusk"), 2));

	// Scale, rats, shells, boars, tier, finds, target
	const TMap<FName, float> EarlyFinds = { { TEXT("Branch"), 1.0f }, { TEXT("Rock"), 1.0f } };
	const TMap<FName, float> LateFinds = { { TEXT("Branch"), 1.0f }, { TEXT("Iron"), 0.6f } };
	Tuning.Levels.Add(MakeLevel(1.00f, 0.8f, 0.0f, 0.2f, 1, EarlyFinds, 0.80f));
	Tuning.Levels.Add(MakeLevel(1.35f, 0.2f, 0.1f, 0.7f, 1, EarlyFinds, 0.85f));
	Tuning.Levels.Add(MakeLevel(1.55f, 0.2f, 0.7f, 0.1f, 2, EarlyFinds, 0.95f));
	Tuning.Levels.Add(MakeLevel(1.75f, 0.7f, 0.1f, 0.2f, 2, LateFinds, 1.05f));
	Tuning.Levels.Add(MakeLevel(2.15f, 0.2f, 0.4f, 0.4f, 3, LateFinds, 1.15f));
	Tuning.Levels[0].Name = TEXT("Entrance");
	Tuning.Levels[1].Name = TEXT("Wildwood");
	Tuning.Levels[2].Name = TEXT("Shellback Cavern");
	Tuning.Levels[3].Name = TEXT("Iron Tunnels");
	Tuning.Levels[4].Name = TEXT("Boar Den");

	// Family, tier, damage, swings a second, cost
	Tuning.Gear.Add(MakeWeapon(TEXT("Rock"), EGearFamily::None, 0, 6, 1.5f, {}));
	Tuning.Gear.Add(MakeWeapon(TEXT("Sharp Rock"), EGearFamily::Blade, 1, 5, 3.0f, { { TEXT("Rock"), 2 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Stone Axe"), EGearFamily::Axe, 1, 8, 2.0f, { { TEXT("Branch"), 1 }, { TEXT("Rope"), 1 }, { TEXT("Rock"), 1 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Stone Hammer"), EGearFamily::Hammer, 1, 15, 1.0f, { { TEXT("Branch"), 2 }, { TEXT("Rock"), 2 }, { TEXT("Rope"), 1 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Plate Blade"), EGearFamily::Blade, 2, 8, 3.0f, { { TEXT("Plate"), 3 }, { TEXT("Branch"), 1 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Bound Axe"), EGearFamily::Axe, 2, 12, 2.0f, { { TEXT("Rope"), 9 }, { TEXT("Branch"), 2 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Tusk Hammer"), EGearFamily::Hammer, 2, 25, 1.0f, { { TEXT("Tusk"), 3 }, { TEXT("Branch"), 2 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Iron Blade"), EGearFamily::Blade, 3, 11, 3.0f, { { TEXT("Iron"), 2 }, { TEXT("Plate"), 4 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Iron Axe"), EGearFamily::Axe, 3, 16, 2.0f, { { TEXT("Iron"), 2 }, { TEXT("Rope"), 6 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Iron Hammer"), EGearFamily::Hammer, 3, 33, 1.0f, { { TEXT("Iron"), 2 }, { TEXT("Tusk"), 4 } }));

	// Family, tier, hit reduction, seconds held, cost
	Tuning.Gear.Add(MakeDefence(TEXT("Bark Padding"), EGearFamily::Padding, 1, 1, 0.0f, { { TEXT("Branch"), 4 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Plate Padding"), EGearFamily::Padding, 2, 2, 0.0f, { { TEXT("Plate"), 3 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Iron Padding"), EGearFamily::Padding, 3, 3, 0.0f, { { TEXT("Iron"), 2 }, { TEXT("Plate"), 5 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Net"), EGearFamily::Net, 1, 0, 1.2f, { { TEXT("Rope"), 6 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Weighted Net"), EGearFamily::Net, 2, 0, 1.3f, { { TEXT("Rope"), 8 }, { TEXT("Rock"), 3 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Iron Net"), EGearFamily::Net, 3, 0, 1.5f, { { TEXT("Rope"), 8 }, { TEXT("Iron"), 2 } }));

	Tuning.PlayerTypes.Add(MakePlayerType(TEXT("Planner"), EGearChoice::LowestCost, 1.0f));
	Tuning.PlayerTypes.Add(MakePlayerType(TEXT("Chaser"), EGearChoice::HighestPower, 1.0f));
	Tuning.PlayerTypes.Add(MakePlayerType(TEXT("Loyalist"), EGearChoice::FavouriteFamily, 1.0f));
	Tuning.PlayerTypes.Add(MakePlayerType(TEXT("Gambler"), EGearChoice::LowestCost, 0.0f));

	Tuning.StartingMaterials = { { TEXT("Branch"), 2 }, { TEXT("Rock"), 2 }, { TEXT("Rope"), 1 } };
	Tuning.BandageCost = { { TEXT("Rope"), 2 } };

	return Tuning;
}

TArray<FTuningKnob> DungeonSamples::MakeDraftKnobs()
{
	TArray<FTuningKnob> Knobs;
	Knobs.Add(MakeKnob(EKnobKind::EnemyHealth, TEXT("Shellback"), NAME_None, 30, 45));
	Knobs.Add(MakeKnob(EKnobKind::EnemyDropAmount, TEXT("Rats"), NAME_None, 1, 4));
	Knobs.Add(MakeKnob(EKnobKind::RecipeCost, TEXT("Bound Axe"), TEXT("Rope"), 5, 12));

	return Knobs;
}

FDungeonTuning DungeonSamples::MakeBenchmarkTuning()
{
	FDungeonTuning Tuning = MakeDraftTuning();

	for (FDungeonEnemy& Enemy : Tuning.Enemies)
	{
		if (Enemy.Name == TEXT("Rats"))
		{
			Enemy.Health = 10;
		}
		else if (Enemy.Name == TEXT("Boar"))
		{
			Enemy.Health = 43;
		}
		else if (Enemy.Name == TEXT("Shellback"))
		{
			Enemy.Health = 41;
		}
	}

	return Tuning;
}

TArray<FTuningKnob> DungeonSamples::MakeBenchmarkKnobs()
{
	// Keep enemy health fixed in this search
	TArray<FTuningKnob> Knobs;
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Rats"), NAME_None, 2, 4));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Boar"), NAME_None, 5, 9));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Shellback"), NAME_None, 3, 7));
	Knobs.Add(MakeKnob(EKnobKind::EnemyDropAmount, TEXT("Rats"), NAME_None, 1, 4));
	Knobs.Add(MakeKnob(EKnobKind::GearDamage, TEXT("Plate Blade"), NAME_None, 7, 10));
	Knobs.Add(MakeKnob(EKnobKind::GearDamage, TEXT("Bound Axe"), NAME_None, 10, 14));
	Knobs.Add(MakeKnob(EKnobKind::RecipeCost, TEXT("Bound Axe"), TEXT("Rope"), 5, 12));
	Knobs.Add(MakeKnob(EKnobKind::RecipeCost, TEXT("Tusk Hammer"), TEXT("Tusk"), 2, 6));

	return Knobs;
}

FDungeonTuning DungeonSamples::MakeExpandedTuning()
{
	FDungeonTuning Tuning = MakeBenchmarkTuning();
	Tuning.MixVariety = 0.45f;
	Tuning.ChestChance = 0.10f;

	Tuning.Enemies.Add(MakeEnemy(TEXT("Cave Spiders"), 3, 12, 0, 4, TEXT("Silk"), 2));
	Tuning.Enemies.Add(MakeEnemy(TEXT("Wraith"), 1, 47, 3, 6, TEXT("Silver"), 2));
	Tuning.Enemies.Add(MakeEnemy(TEXT("Iron Golem"), 1, 58, 3, 6, TEXT("Steel"), 2));
	Tuning.Enemies.Add(MakeEnemy(TEXT("Ash Drake"), 1, 68, 3, 7, TEXT("Obsidian"), 2));

	Tuning.Gear.Add(MakeWeapon(TEXT("Silver Blade"), EGearFamily::Blade, 4, 18, 3.0f, { { TEXT("Silver"), 5 }, { TEXT("Iron"), 3 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Steel Axe"), EGearFamily::Axe, 4, 27, 2.0f, { { TEXT("Steel"), 5 }, { TEXT("Rope"), 6 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Golem Maul"), EGearFamily::Hammer, 4, 54, 1.0f, { { TEXT("Steel"), 6 }, { TEXT("Silver"), 2 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Steel Plate"), EGearFamily::Padding, 4, 4, 0.0f, { { TEXT("Steel"), 4 }, { TEXT("Silk"), 2 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Silk Snare"), EGearFamily::Net, 4, 0, 1.5f, { { TEXT("Silk"), 6 }, { TEXT("Iron"), 2 } }));

	Tuning.Gear.Add(MakeWeapon(TEXT("Obsidian Blade"), EGearFamily::Blade, 5, 25, 3.0f, { { TEXT("Obsidian"), 5 }, { TEXT("Silver"), 4 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Drake Axe"), EGearFamily::Axe, 5, 39, 2.0f, { { TEXT("Obsidian"), 5 }, { TEXT("Steel"), 4 } }));
	Tuning.Gear.Add(MakeWeapon(TEXT("Ash Hammer"), EGearFamily::Hammer, 5, 78, 1.0f, { { TEXT("Obsidian"), 7 }, { TEXT("Steel"), 3 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Drake Plate"), EGearFamily::Padding, 5, 5, 0.0f, { { TEXT("Obsidian"), 4 }, { TEXT("Steel"), 3 } }));
	Tuning.Gear.Add(MakeDefence(TEXT("Silver Binding"), EGearFamily::Net, 5, 0, 2.0f, { { TEXT("Silk"), 9 }, { TEXT("Silver"), 4 } }));

	// Expand encounters and material drops
	Tuning.Levels[2].EnemyMix = { { TEXT("Rats"), 0.20f }, { TEXT("Shellback"), 0.50f }, { TEXT("Cave Spiders"), 0.30f } };
	Tuning.Levels[3].EnemyMix = { { TEXT("Rats"), 0.40f }, { TEXT("Cave Spiders"), 0.40f }, { TEXT("Boar"), 0.20f } };
	Tuning.Levels[4].EnemyMix = { { TEXT("Boar"), 0.35f }, { TEXT("Shellback"), 0.25f }, { TEXT("Wraith"), 0.40f } };

	const TMap<FName, float> Mines = { { TEXT("Iron"), 0.8f }, { TEXT("Silver"), 0.65f }, { TEXT("Steel"), 0.5f } };
	const TMap<FName, float> Forge = { { TEXT("Steel"), 0.8f }, { TEXT("Silver"), 0.4f }, { TEXT("Silk"), 0.35f }, { TEXT("Obsidian"), 0.45f } };
	const TMap<FName, float> Caldera = { { TEXT("Obsidian"), 0.5f }, { TEXT("Steel"), 0.6f }, { TEXT("Silk"), 0.3f } };

	const auto AddDepth = [&Tuning](FName Name, float Scale, int32 Tier, float Target,
		const TMap<FName, float>& Mix, const TMap<FName, float>& Finds)
	{
		FDungeonLevel Level;
		Level.Name = Name;
		Level.Scale = Scale;
		Level.GearTier = Tier;
		Level.TargetChallenge = Target;
		Level.EnemyMix = Mix;
		Level.FoundPerRoom = Finds;
		Tuning.Levels.Add(Level);
	};

	AddDepth(TEXT("Silver Crypt"), 2.30f, 4, 1.18f,
		{ { TEXT("Wraith"), 0.55f }, { TEXT("Cave Spiders"), 0.30f }, { TEXT("Boar"), 0.15f } }, Mines);
	AddDepth(TEXT("Iron Foundry"), 2.55f, 4, 1.22f,
		{ { TEXT("Iron Golem"), 0.55f }, { TEXT("Wraith"), 0.30f }, { TEXT("Shellback"), 0.15f } }, Forge);
	AddDepth(TEXT("Forgotten Forge"), 2.80f, 4, 1.26f,
		{ { TEXT("Iron Golem"), 0.45f }, { TEXT("Cave Spiders"), 0.35f }, { TEXT("Wraith"), 0.20f } }, Forge);
	AddDepth(TEXT("Ash Caldera"), 3.10f, 5, 1.30f,
		{ { TEXT("Ash Drake"), 0.45f }, { TEXT("Iron Golem"), 0.35f }, { TEXT("Wraith"), 0.20f } }, Caldera);
	AddDepth(TEXT("Drake Sanctum"), 3.40f, 5, 1.35f,
		{ { TEXT("Ash Drake"), 0.60f }, { TEXT("Iron Golem"), 0.25f }, { TEXT("Cave Spiders"), 0.15f } }, Caldera);

	return Tuning;
}

TArray<FTuningKnob> DungeonSamples::MakeExpandedKnobs()
{
	TArray<FTuningKnob> Knobs = MakeBenchmarkKnobs();
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Cave Spiders"), NAME_None, 3, 6));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Wraith"), NAME_None, 4, 8));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHealth, TEXT("Iron Golem"), NAME_None, 48, 72));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Iron Golem"), NAME_None, 4, 8));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHit, TEXT("Ash Drake"), NAME_None, 5, 10));
	Knobs.Add(MakeKnob(EKnobKind::EnemyHealth, TEXT("Ash Drake"), NAME_None, 56, 84));
	Knobs.Add(MakeKnob(EKnobKind::GearDamage, TEXT("Silver Blade"), NAME_None, 16, 22));
	Knobs.Add(MakeKnob(EKnobKind::GearDamage, TEXT("Steel Axe"), NAME_None, 24, 32));
	Knobs.Add(MakeKnob(EKnobKind::GearDamage, TEXT("Drake Axe"), NAME_None, 34, 45));
	Knobs.Add(MakeKnob(EKnobKind::RecipeCost, TEXT("Golem Maul"), TEXT("Steel"), 3, 8));
	return Knobs;
}

namespace
{
	// Preserve constness of the tuning data
	template <typename ValueType, typename TuningType>
	ValueType* FindKnobValue(TuningType& Tuning, const FTuningKnob& Knob)
	{
		for (auto& Enemy : Tuning.Enemies)
		{
			if (Enemy.Name != Knob.Target)
			{
				continue;
			}

			switch (Knob.Kind)
			{
			case EKnobKind::EnemyHealth:
				return &Enemy.Health;
			case EKnobKind::EnemyHit:
				return &Enemy.Hit;
			case EKnobKind::EnemyDropAmount:
				return &Enemy.DropAmount;
			default:
				break;
			}
		}

		for (auto& Gear : Tuning.Gear)
		{
			if (Gear.Name != Knob.Target)
			{
				continue;
			}

			switch (Knob.Kind)
			{
			case EKnobKind::GearDamage:
				return &Gear.Damage;
			case EKnobKind::RecipeCost:
				return Gear.Cost.Find(Knob.Material);
			default:
				break;
			}
		}

		UE_LOG(LogCurveTool, Warning, TEXT("Tuning knob target not found: %s"), *Knob.GetLabel());

		return nullptr;
	}
}

FString TuningKnobs::GetValidationError(const FDungeonTuning& Tuning, const TArray<FTuningKnob>& Knobs)
{
	for (const FTuningKnob& Knob : Knobs)
	{
		const int32* Value = FindKnobValue<const int32>(Tuning, Knob);
		const bool bPositiveMinimum = Knob.Kind == EKnobKind::EnemyHealth ||
			Knob.Kind == EKnobKind::EnemyHit || Knob.Kind == EKnobKind::GearDamage;
		const int32 MinimumAllowed = bPositiveMinimum ? 1 : 0;
		if (!Value || Knob.Minimum < MinimumAllowed || Knob.Minimum > Knob.Maximum)
		{
			return FString::Printf(TEXT("Check the target and limits for %s."), *Knob.GetLabel());
		}
	}
	return FString();
}

int32 TuningKnobs::GetValue(const FDungeonTuning& Tuning, const FTuningKnob& Knob)
{
	const int32* Value = FindKnobValue<const int32>(Tuning, Knob);

	return Value != nullptr ? *Value : 0;
}

void TuningKnobs::SetValue(FDungeonTuning& Tuning, const FTuningKnob& Knob, int32 NewValue)
{
	int32* Value = FindKnobValue<int32>(Tuning, Knob);

	if (Value != nullptr)
	{
		*Value = NewValue;
	}
}
