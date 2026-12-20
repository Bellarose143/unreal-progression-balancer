#pragma once

#include "DungeonTypes.h"

// One player's result per level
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

// Aggregated results per level
struct FLevelSummary
{
	int32 LevelIndex = 0;
	int32 PlayersWhoArrived = 0;
	float AverageChallenge = 0.0f;
	float TargetChallenge = 0.0f;
	float FirstTripClearRate = 0.0f;
	float QuitRate = 0.0f;
	ELevelVerdict Verdict = ELevelVerdict::OnTarget;

	// 90th percentile of arrival challenge
	float UnluckyChallenge = 0.0f;
};

namespace DungeonSimulator
{
	// One entry per level reached
	TArray<FPlayerLevelResult> SimulateOnePlayer(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 Seed);

	// Results from every simulated player
	TArray<FPlayerLevelResult> SimulateManyPlayers(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 PlayerCount, int32 FirstSeed = 1);

	// One entry per level in the tuning
	TArray<FLevelSummary> SummarizeLevels(const FDungeonTuning& Tuning, const TArray<FPlayerLevelResult>& Results);

	// 0 means exactly on the curve
	float GetDistanceFromCurve(const TArray<FLevelSummary>& Summaries);

	// Seeded encounter variation
	FDungeonTuning RollRandomWorld(const FDungeonTuning& Tuning, int32 Seed);

	FString GetVerdictText(ELevelVerdict Verdict);

	// The level list as text, one line each
	TArray<FString> DescribeSummaries(const TArray<FLevelSummary>& Summaries);
}
