#include "CurveSearch.h"
#include "DungeonSimulator.h"
#include "FightMath.h"
#include "HAL/IConsoleManager.h"

namespace
{
	FString GetArgument(const TArray<FString>& Arguments, int32 Index, const FString& Fallback)
	{
		return Arguments.IsValidIndex(Index) ? Arguments[Index] : Fallback;
	}

	bool CheckAsset(const UDungeonTuningAsset& Asset, bool bSearching = false)
	{
		FString Error = Asset.Tuning.GetValidationError();
		if (Error.IsEmpty() && (Asset.PlayersPerTry <= 0 || (bSearching && Asset.MaxTries <= 0)))
		{
			Error = TEXT("Players per try and search tries must be positive.");
		}
		if (Error.IsEmpty() && bSearching)
		{
			Error = TuningKnobs::GetValidationError(Asset.Tuning, Asset.Knobs);
		}
		if (Error.IsEmpty()) return true;

		UE_LOG(LogCurveTool, Warning, TEXT("%s"), *Error);
		return false;
	}

	void PrintLines(const TArray<FString>& Lines)
	{
		for (const FString& Line : Lines)
		{
			UE_LOG(LogCurveTool, Display, TEXT("%s"), *Line);
		}
	}

	// Compare combat costs using tier gear
	void PrintFights(const TArray<FString>& Arguments)
	{
		const UDungeonTuningAsset* Asset = UDungeonTuningAsset::LoadByName(GetArgument(Arguments, 0, TEXT("Expanded")));

		if (!Asset || !CheckAsset(*Asset)) return;
		for (int32 LevelIndex = 0; LevelIndex < Asset->Tuning.Levels.Num(); ++LevelIndex)
		{
			const FDungeonLevel& Level = Asset->Tuning.Levels[LevelIndex];

			for (const FDungeonGear& Gear : Asset->Tuning.Gear)
			{
				if (Gear.Slot != EGearSlot::Weapon || Gear.Tier != Level.GearTier)
				{
					continue;
				}

				FString Line = FString::Printf(TEXT("Level %d, %s:"), LevelIndex + 1, *Gear.Name.ToString());

				for (const FDungeonEnemy& Enemy : Asset->Tuning.Enemies)
				{
					Line += FString::Printf(TEXT("  %s %.1f"), *Enemy.Name.ToString(), FightMath::GetFightCost(Enemy, Level, Gear, nullptr));
				}

				UE_LOG(LogCurveTool, Display, TEXT("%s"), *Line);
			}
		}
	}

	void PrintOnePlayer(const TArray<FString>& Arguments)
	{
		const UDungeonTuningAsset* Asset = UDungeonTuningAsset::LoadByName(GetArgument(Arguments, 1, TEXT("Expanded")));
		if (!Asset || !CheckAsset(*Asset)) return;
		const int32 Seed = FCString::Atoi(*GetArgument(Arguments, 0, TEXT("1")));

		for (const FPlayerLevelResult& Result : DungeonSimulator::SimulateOnePlayer(Asset->Tuning, Asset->Tuning.PlayerTypes[0], Seed))
		{
			UE_LOG(LogCurveTool, Display, TEXT("Level %d   challenge %.2f   %s + %s   trips %d   deaths %d   %s"),
				Result.LevelIndex + 1,
				Result.ArrivalChallenge,
				*Result.Weapon.ToString(),
				*Result.Defence.ToString(),
				Result.Trips,
				Result.Deaths,
				Result.bClearedLevel ? TEXT("cleared") : TEXT("QUIT"));
		}
	}

	void PrintSimulation(const TArray<FString>& Arguments)
	{
		const UDungeonTuningAsset* Asset = UDungeonTuningAsset::LoadByName(GetArgument(Arguments, 0, TEXT("Expanded")));
		if (!Asset || !CheckAsset(*Asset)) return;
		const int32 TypeIndex = FCString::Atoi(*GetArgument(Arguments, 1, TEXT("0")));

		if (!Asset->Tuning.PlayerTypes.IsValidIndex(TypeIndex))
		{
			UE_LOG(LogCurveTool, Warning, TEXT("There is no player type %d"), TypeIndex);
			return;
		}

		const FDungeonPlayerType& PlayerType = Asset->Tuning.PlayerTypes[TypeIndex];
		const TArray<FPlayerLevelResult> Results = DungeonSimulator::SimulateManyPlayers(Asset->Tuning, PlayerType, Asset->PlayersPerTry);

		UE_LOG(LogCurveTool, Display, TEXT("%s, %d players"), *PlayerType.Name.ToString(), Asset->PlayersPerTry);
		PrintLines(DungeonSimulator::DescribeSummaries(DungeonSimulator::SummarizeLevels(Asset->Tuning, Results)));
	}

	void PrintSearch(const TArray<FString>& Arguments)
	{
		const UDungeonTuningAsset* Asset = UDungeonTuningAsset::LoadByName(GetArgument(Arguments, 0, TEXT("Expanded")));
		if (!Asset || !CheckAsset(*Asset, true)) return;
		const int32 TypeIndex = FCString::Atoi(*GetArgument(Arguments, 1, TEXT("0")));
		if (!Asset->Tuning.PlayerTypes.IsValidIndex(TypeIndex)) return;
		const FCurveSearchResult Result = CurveSearch::SearchTowardCurve(Asset->Tuning, Asset->Knobs, Asset->PlayersPerTry, Asset->MaxTries, TypeIndex);
		const TArray<FPlayerLevelResult> PlayersAfter = DungeonSimulator::SimulateManyPlayers(Result.BestTuning, Result.BestTuning.PlayerTypes[TypeIndex], Asset->PlayersPerTry);

		PrintLines(CurveSearch::DescribeChanges(Asset->Tuning, Result.BestTuning, Asset->Knobs));
		UE_LOG(LogCurveTool, Display, TEXT("%d tries in %.2f seconds, distance %.3f to %.3f"), Result.Tries, Result.Seconds, Result.StartDistance, Result.BestDistance);
		PrintLines(DungeonSimulator::DescribeSummaries(DungeonSimulator::SummarizeLevels(Result.BestTuning, PlayersAfter)));
	}

	FAutoConsoleCommand FightsCommand(TEXT("CurveTool.Fights"), TEXT("Compare fight costs without defence. [preset or asset path]"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&PrintFights));
	FAutoConsoleCommand OnePlayerCommand(TEXT("CurveTool.OnePlayer"), TEXT("Simulate one player's journey. [seed] [preset or asset path]"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&PrintOnePlayer));
	FAutoConsoleCommand SimulateCommand(TEXT("CurveTool.Simulate"), TEXT("Simulate players against the target curve. [preset or asset path] [player type]"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&PrintSimulation));
	FAutoConsoleCommand SearchCommand(TEXT("CurveTool.Search"), TEXT("Search for tuning closer to the curve. [preset or asset path] [player type]"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&PrintSearch));
}
