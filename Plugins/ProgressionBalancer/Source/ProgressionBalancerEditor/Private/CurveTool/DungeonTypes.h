#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DungeonTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCurveTool, Log, All);

UENUM()
enum class EGearSlot : uint8
{
	Weapon,
	Defence
};

UENUM()
enum class EGearFamily : uint8
{
	None,
	Blade,
	Axe,
	Hammer,
	Padding,
	Net
};

// How a player type picks gear
UENUM()
enum class EGearChoice : uint8
{
	LowestCost,
	HighestPower,
	FavouriteFamily
};

UENUM()
enum class ETripResult : uint8
{
	Cleared,
	WentHome,
	Died
};

UENUM()
enum class ELevelVerdict : uint8
{
	OnTarget,
	TooHard,
	TooEasy
};

// Which number a knob turns
UENUM()
enum class EKnobKind : uint8
{
	EnemyHealth,
	EnemyHit,
	EnemyDropAmount,
	GearDamage,
	RecipeCost
};

USTRUCT()
struct FDungeonEnemy
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Enemy")
	FName Name;

	// How many attack at once
	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = 1))
	int32 Count = 1;

	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = 1))
	int32 Health = 1;

	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = 0))
	int32 Armor = 0;

	// Damage per second to the player
	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = 1))
	int32 Hit = 1;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	FName DropMaterial;

	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = 0))
	int32 DropAmount = 0;
};

USTRUCT()
struct FDungeonGear
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Gear")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "Gear")
	EGearSlot Slot = EGearSlot::Weapon;

	UPROPERTY(EditAnywhere, Category = "Gear")
	EGearFamily Family = EGearFamily::None;

	UPROPERTY(EditAnywhere, Category = "Gear")
	int32 Tier = 0;

	// Weapons only
	UPROPERTY(EditAnywhere, Category = "Gear")
	int32 Damage = 0;

	// Weapons only
	UPROPERTY(EditAnywhere, Category = "Gear")
	float SwingsPerSecond = 0.0f;

	// Padding: taken off every hit
	UPROPERTY(EditAnywhere, Category = "Gear")
	int32 HitReduction = 0;

	// Nets: seconds without attacks
	UPROPERTY(EditAnywhere, Category = "Gear")
	float SecondsHeld = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Gear")
	TMap<FName, int32> Cost;

	// The number an item sheet would show
	float GetPower() const;
};

USTRUCT()
struct FDungeonLevel
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Level")
	FName Name;

	// Multiplies enemy health, armor and hit
	UPROPERTY(EditAnywhere, Category = "Level")
	float Scale = 1.0f;

	// Enemy name to chance, adds up to 1
	UPROPERTY(EditAnywhere, Category = "Level")
	TMap<FName, float> EnemyMix;

	UPROPERTY(EditAnywhere, Category = "Level")
	int32 GearTier = 1;

	// Material name to amount per room
	UPROPERTY(EditAnywhere, Category = "Level")
	TMap<FName, float> FoundPerRoom;

	// The designer's curve at this level
	UPROPERTY(EditAnywhere, Category = "Curve")
	float TargetChallenge = 1.0f;

	// How far off still counts as on target
	UPROPERTY(EditAnywhere, Category = "Curve")
	float AllowedDrift = 0.12f;
};

USTRUCT()
struct FDungeonPlayerType
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Player")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "Player")
	EGearChoice GearChoice = EGearChoice::LowestCost;

	// 1 is careful, 0 never goes home
	UPROPERTY(EditAnywhere, Category = "Player")
	float Caution = 1.0f;
};

USTRUCT()
struct FDungeonTuning
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Dungeon", meta = (TitleProperty = "Name"))
	TArray<FDungeonEnemy> Enemies;

	UPROPERTY(EditAnywhere, Category = "Dungeon", meta = (TitleProperty = "Name"))
	TArray<FDungeonLevel> Levels;

	UPROPERTY(EditAnywhere, Category = "Dungeon", meta = (TitleProperty = "Name"))
	TArray<FDungeonGear> Gear;

	// The selected player type is simulated
	UPROPERTY(EditAnywhere, Category = "Players", meta = (TitleProperty = "Name"))
	TArray<FDungeonPlayerType> PlayerTypes;

	UPROPERTY(EditAnywhere, Category = "Players")
	TMap<FName, int32> StartingMaterials;

	UPROPERTY(EditAnywhere, Category = "Players")
	int32 MaxHealth = 100;

	UPROPERTY(EditAnywhere, Category = "Healing")
	int32 HealAmount = 20;

	UPROPERTY(EditAnywhere, Category = "Healing")
	int32 StartingHeals = 1;

	UPROPERTY(EditAnywhere, Category = "Healing")
	int32 MaxHeals = 3;

	UPROPERTY(EditAnywhere, Category = "Healing")
	TMap<FName, int32> BandageCost;

	UPROPERTY(EditAnywhere, Category = "Healing")
	float AppleChance = 0.25f;

	UPROPERTY(EditAnywhere, Category = "Trips")
	int32 RoomsPerTrip = 5;

	// The player quits after this many trips
	UPROPERTY(EditAnywhere, Category = "Trips")
	int32 MaxTrips = 12;

	// Step 9: 0 gives everyone the same mix
	UPROPERTY(EditAnywhere, Category = "Random World", meta = (ClampMin = 0, ClampMax = 1))
	float MixVariety = 0.0f;

	// Step 9: chance per room to find gear
	UPROPERTY(EditAnywhere, Category = "Random World", meta = (ClampMin = 0, ClampMax = 1))
	float ChestChance = 0.0f;

	const FDungeonEnemy* FindEnemy(FName EnemyName) const;
	FString GetValidationError() const;
};

// A number the tool may change, with limits
USTRUCT()
struct FTuningKnob
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Knob")
	EKnobKind Kind = EKnobKind::RecipeCost;

	// Enemy or gear name
	UPROPERTY(EditAnywhere, Category = "Knob")
	FName Target;

	// Recipe cost only
	UPROPERTY(EditAnywhere, Category = "Knob")
	FName Material;

	UPROPERTY(EditAnywhere, Category = "Knob")
	int32 Minimum = 1;

	UPROPERTY(EditAnywhere, Category = "Knob")
	int32 Maximum = 10;

	FString GetLabel() const;
};

UCLASS(BlueprintType)
class UDungeonTuningAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UDungeonTuningAsset();

	UPROPERTY(EditAnywhere, Category = "Tuning")
	FDungeonTuning Tuning;

	UPROPERTY(EditAnywhere, Category = "Search")
	TArray<FTuningKnob> Knobs;

	UPROPERTY(EditAnywhere, Category = "Search", meta = (ClampMin = 1))
	int32 PlayersPerTry = 1000;

	UPROPERTY(EditAnywhere, Category = "Search", meta = (ClampMin = 1))
	int32 MaxTries = 200;

	// Never ends up in a packaged game
	virtual bool IsEditorOnly() const override { return true; }

	// Create a temporary, editable sample.
	static UDungeonTuningAsset* CreateSample(FName Preset);
	static UDungeonTuningAsset* LoadByName(const FString& AssetName);

	// Puts the draft dungeon back
	UFUNCTION(CallInEditor, Category = "Reset")
	void ResetToDraft();

	// Sets up the step 5 race
	UFUNCTION(CallInEditor, Category = "Reset")
	void ResetToRace();

	UFUNCTION(CallInEditor, Category = "Reset")
	void ResetToExpanded();
};

namespace DungeonDraft
{
	// The checks are measured on this draft
	FDungeonTuning MakeDraftTuning();
	TArray<FTuningKnob> MakeDraftKnobs();

	// The draft with a problem planted in it
	FDungeonTuning MakeRaceTuning();
	TArray<FTuningKnob> MakeRaceKnobs();

	FDungeonTuning MakeExpandedTuning();
	TArray<FTuningKnob> MakeExpandedKnobs();
}

namespace TuningKnobs
{
	FString GetValidationError(const FDungeonTuning& Tuning, const TArray<FTuningKnob>& Knobs);
	int32 GetValue(const FDungeonTuning& Tuning, const FTuningKnob& Knob);

	void SetValue(FDungeonTuning& Tuning, const FTuningKnob& Knob, int32 NewValue);
}
