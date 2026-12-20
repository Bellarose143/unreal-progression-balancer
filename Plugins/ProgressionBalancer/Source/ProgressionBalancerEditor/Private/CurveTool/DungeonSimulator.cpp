#include "DungeonSimulator.h"
#include "SimulatedPlayer.h"

TArray<FPlayerLevelResult> DungeonSimulator::SimulateOnePlayer(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 Seed)
{
	const FDungeonTuning World = RollRandomWorld(Tuning, Seed);
	FSimulatedPlayer Player(World, PlayerType, Seed);
	TArray<FPlayerLevelResult> Results;

	for (int32 LevelIndex = 0; LevelIndex < World.Levels.Num(); ++LevelIndex)
	{
		const FDungeonLevel& Level = World.Levels[LevelIndex];
		FPlayerLevelResult LevelResult;
		LevelResult.LevelIndex = LevelIndex;

		while (!LevelResult.bClearedLevel && LevelResult.Trips < World.MaxTrips)
		{
			Player.CraftAtCamp(Level);

			// Record the kit before the first trip
			if (LevelResult.Trips == 0)
			{
				LevelResult.ArrivalChallenge = Player.GetArrivalChallenge(Level);
				const FGearKit BestKit = Player.PickBestKit(Level);
				if (!BestKit.Weapon) return Results;

				LevelResult.WeaponPower = BestKit.Weapon->GetPower();
				LevelResult.Weapon = BestKit.Weapon->Name;
				LevelResult.Defence = BestKit.Defence == nullptr ? NAME_None : BestKit.Defence->Name;
			}

			const ETripResult TripResult = Player.TakeTrip(Level);
			LevelResult.Trips++;

			switch (TripResult)
			{
			case ETripResult::Cleared:
				LevelResult.bClearedLevel = true;
				if (LevelResult.Trips == 1)
				{
					LevelResult.bClearedFirstTrip = true;
				}
				break;
			case ETripResult::Died:
				LevelResult.bClearedLevel = false;
				LevelResult.Deaths++;
				break;
			case ETripResult::WentHome:
				LevelResult.bClearedLevel = false;
				break;
			default:
				return Results;
			}
		}

		Results.Add(LevelResult);
		if (!LevelResult.bClearedLevel)
		{
			break;
		}
	}

	return Results;
}

TArray<FPlayerLevelResult> DungeonSimulator::SimulateManyPlayers(const FDungeonTuning& Tuning, const FDungeonPlayerType& PlayerType, int32 PlayerCount, int32 FirstSeed)
{
	TArray<FPlayerLevelResult> AllResults;

	for (int32 PlayerIndex = 0; PlayerIndex < PlayerCount; ++PlayerIndex)
	{
		AllResults.Append(SimulateOnePlayer(Tuning, PlayerType, FirstSeed + PlayerIndex));
	}

	return AllResults;
}

TArray<FLevelSummary> DungeonSimulator::SummarizeLevels(const FDungeonTuning& Tuning, const TArray<FPlayerLevelResult>& Results)
{
	TArray<FLevelSummary> Summaries;

	for (int32 LevelIndex = 0; LevelIndex < Tuning.Levels.Num(); ++LevelIndex)
	{
		const FDungeonLevel& Level = Tuning.Levels[LevelIndex];
		FLevelSummary LevelSummary;
		LevelSummary.LevelIndex = LevelIndex;
		LevelSummary.TargetChallenge = Level.TargetChallenge;

		float ChallengeTotal = 0.0f;
		int32 ArrivalTotal = 0;
		int32 FirstClearedTotal = 0;
		int32 QuitTotal = 0;
		TArray<float> Challenges;

		for (const FPlayerLevelResult& Result : Results)
		{
			if (Result.LevelIndex == LevelIndex)
			{
				ArrivalTotal++;
				Challenges.Add(Result.ArrivalChallenge);
				ChallengeTotal += Result.ArrivalChallenge;

				if (Result.bClearedFirstTrip)
				{
					FirstClearedTotal++;
				}

				if (!Result.bClearedLevel)
				{
					QuitTotal++;
				}
			}
		}

		if (ArrivalTotal > 0)
		{
			LevelSummary.FirstTripClearRate = FirstClearedTotal / static_cast<float>(ArrivalTotal);
			LevelSummary.QuitRate = QuitTotal / static_cast<float>(ArrivalTotal);
			LevelSummary.PlayersWhoArrived = ArrivalTotal;
			LevelSummary.AverageChallenge = ChallengeTotal / static_cast<float>(ArrivalTotal);

			Challenges.Sort();
			const int32 PercentileIndex = FMath::Min(Challenges.Num() - 1, FMath::FloorToInt(LevelSummary.PlayersWhoArrived * 0.9f));
			LevelSummary.UnluckyChallenge = Challenges[PercentileIndex];
		}

		const float Drift = LevelSummary.AverageChallenge - LevelSummary.TargetChallenge;
		if (Drift > Level.AllowedDrift)
		{
			LevelSummary.Verdict = ELevelVerdict::TooHard;
		}
		else if (Drift < -Level.AllowedDrift)
		{
			LevelSummary.Verdict = ELevelVerdict::TooEasy;
		}

		Summaries.Add(LevelSummary);
	}

	return Summaries;
}

float DungeonSimulator::GetDistanceFromCurve(const TArray<FLevelSummary>& Summaries)
{
	if (Summaries.IsEmpty())
	{
		return 0.0f;
	}
	float TotalGap = 0.0f;

	for (const FLevelSummary& Summary : Summaries)
	{
		TotalGap += FMath::Square(Summary.AverageChallenge - Summary.TargetChallenge);
	}

	return FMath::Sqrt(TotalGap / Summaries.Num());
}

FDungeonTuning DungeonSimulator::RollRandomWorld(const FDungeonTuning& Tuning, int32 Seed)
{
	FDungeonTuning RandomizedTuning = Tuning;
	if (Tuning.MixVariety <= 0.0f) return RandomizedTuning;

	const int32 WorldSeed = HashCombine(GetTypeHash(Seed), 12345U);
	FRandomStream Random(WorldSeed);

	for (FDungeonLevel& Level : RandomizedTuning.Levels)
	{
		float LevelTotal = 0.0f;

		for (TPair<FName, float>& EnemyMix : Level.EnemyMix)
		{
			EnemyMix.Value *= Random.FRandRange(1.0f - Tuning.MixVariety, 1.0f + Tuning.MixVariety);
			LevelTotal += EnemyMix.Value;
		}

		if (LevelTotal <= 0.0f)
		{
			continue;
		}

		// Normalize the randomized chances
		for (TPair<FName, float>& EnemyMix : Level.EnemyMix)
		{
			EnemyMix.Value /= LevelTotal;
		}
	}

	return RandomizedTuning;
}

FString DungeonSimulator::GetVerdictText(ELevelVerdict Verdict)
{
	switch (Verdict)
	{
	case ELevelVerdict::TooHard:
		return TEXT("TOO HARD");
	case ELevelVerdict::TooEasy:
		return TEXT("TOO EASY");
	default:
		return TEXT("on target");
	}
}

TArray<FString> DungeonSimulator::DescribeSummaries(const TArray<FLevelSummary>& Summaries)
{
	TArray<FString> Lines;

	for (const FLevelSummary& Summary : Summaries)
	{
		Lines.Add(FString::Printf(TEXT("Level %d   target %.2f   actual %.2f   unlucky %.2f   first try %.0f%%   quit %.0f%%   %s"),
			Summary.LevelIndex + 1,
			Summary.TargetChallenge,
			Summary.AverageChallenge,
			Summary.UnluckyChallenge,
			Summary.FirstTripClearRate * 100.0f,
			Summary.QuitRate * 100.0f,
			*GetVerdictText(Summary.Verdict)));
	}

	Lines.Add(FString::Printf(TEXT("Distance from the curve: %.3f"), GetDistanceFromCurve(Summaries)));

	return Lines;
}
