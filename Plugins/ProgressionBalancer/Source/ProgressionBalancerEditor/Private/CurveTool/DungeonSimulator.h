#pragma once

#include "DungeonTypes.h"

// How one player did on one level
struct FPlayerLevelResult
{
	int32 LevelIndex = 0;
	float ArrivalChallenge = 0.0f;
	float WeaponPower = 0.0f;
	FName Weapon;
	FName Defence;
	int32 Trips = 0;
	int32 Deaths = 0;
	bool bClearedFirstTrip = false;
	bool bClearedLevel = false;
};

// How everyone did on one level
struct FLevelSummary
{
	int32 LevelIndex = 0;
	int32 PlayersWhoArrived = 0;
	float AverageChallenge = 0.0f;
	float TargetChallenge = 0.0f;
	float FirstTripClearRate = 0.0f;
	float QuitRate = 0.0f;
	ELevelVerdict Verdict = ELevelVerdict::OnTarget;

	// Step 9: 1 in 10 players has it harder
	float UnluckyChallenge = 0.0f;
};

namespace DungeonSimulator
{
	// One entry per level reached
	TArray<FPlayerLevelResult> SimulateOnePlayer(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 Seed);

	// Everyone's entries in one list
	TArray<FPlayerLevelResult> SimulateManyPlayers(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 PlayerCount, int32 FirstSeed = 1);

	// One entry per level in the tuning
	TArray<FLevelSummary> SummarizeLevels(const FDungeonTuning& Tuning, const TArray<FPlayerLevelResult>& Results);

	// 0 means exactly on the curve
	float GetDistanceFromCurve(const TArray<FLevelSummary>& Summaries);

	// Step 9: this player's own dungeon
	FDungeonTuning RollRandomWorld(const FDungeonTuning& Tuning, int32 Seed);

	FString GetVerdictText(ELevelVerdict Verdict);

	// The level list as text, one line each
	TArray<FString> DescribeSummaries(const TArray<FLevelSummary>& Summaries);
}
