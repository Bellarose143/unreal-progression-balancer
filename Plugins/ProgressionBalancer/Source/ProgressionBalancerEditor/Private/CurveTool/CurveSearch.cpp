#include "CurveSearch.h"
#include "DungeonSimulator.h"

float CurveSearch::ScoreTuning(const FDungeonTuning& Tuning, int32 PlayerCount, int32 PlayerTypeIndex)
{
	const FDungeonPlayerType& PlayerType = Tuning.PlayerTypes[PlayerTypeIndex];
	const TArray<FPlayerLevelResult> Results = DungeonSimulator::SimulateManyPlayers(Tuning, PlayerType, PlayerCount);
	const TArray<FLevelSummary> Summaries = DungeonSimulator::SummarizeLevels(Tuning, Results);

	return DungeonSimulator::GetDistanceFromCurve(Summaries);
}

FCurveSearchResult CurveSearch::SearchTowardCurve(const FDungeonTuning& StartTuning, const TArray<FTuningKnob>& Knobs, int32 PlayersPerTry, int32 MaxTries, int32 PlayerTypeIndex)
{
	const double StartTime = FPlatformTime::Seconds();
	FCurveSearchResult Result;
	Result.BestTuning = StartTuning;

	Result.StartDistance = ScoreTuning(StartTuning, PlayersPerTry, PlayerTypeIndex);
	Result.BestDistance = Result.StartDistance;
	bool bFoundBetterTuning = true;

	while (bFoundBetterTuning && Result.Tries < MaxTries)
	{
		FDungeonTuning BestThisRound = Result.BestTuning;
		float BestDistanceThisRound = Result.BestDistance;
		bFoundBetterTuning = false;

		for (const FTuningKnob& Knob : Knobs)
		{
			for (const int32 Nudge : { -1, 1 })
			{
				if (Result.Tries >= MaxTries)
				{
					break;
				}

				const int32 NewValue = TuningKnobs::GetValue(Result.BestTuning, Knob) + Nudge;
				if (NewValue > Knob.Maximum || NewValue < Knob.Minimum)
				{
					continue;
				}

				FDungeonTuning TuningCandidate = Result.BestTuning;
				TuningKnobs::SetValue(TuningCandidate, Knob, NewValue);

				const float CandidateDistance = ScoreTuning(TuningCandidate, PlayersPerTry, PlayerTypeIndex);
				Result.Tries++;

				if (CandidateDistance < BestDistanceThisRound)
				{
					bFoundBetterTuning = true;
					BestDistanceThisRound = CandidateDistance;
					BestThisRound = TuningCandidate;
				}
			}
		}

		Result.BestDistance = BestDistanceThisRound;
		Result.BestTuning = BestThisRound;
	}

	Result.Seconds = FPlatformTime::Seconds() - StartTime;

	return Result;
}

TArray<FString> CurveSearch::DescribeChanges(const FDungeonTuning& Before, const FDungeonTuning& After, const TArray<FTuningKnob>& Knobs)
{
	TArray<FString> Changes;

	for (const FTuningKnob& Knob : Knobs)
	{
		const int32 OldValue = TuningKnobs::GetValue(Before, Knob);
		const int32 NewValue = TuningKnobs::GetValue(After, Knob);

		if (OldValue != NewValue)
		{
			Changes.Add(FString::Printf(TEXT("%s: %d to %d"), *Knob.GetLabel(), OldValue, NewValue));
		}
	}

	return Changes;
}
