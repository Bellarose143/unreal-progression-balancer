#pragma once

#include "DungeonTypes.h"

struct FCurveSearchResult
{
	FDungeonTuning BestTuning;
	float StartDistance = 0.0f;
	float BestDistance = 0.0f;
	int32 Tries = 0;
	double Seconds = 0.0;
};

namespace CurveSearch
{
	// Simulates this tuning, returns its distance
	float ScoreTuning(const FDungeonTuning& Tuning, int32 PlayerCount, int32 PlayerTypeIndex = 0);

	// Each round keeps the one nudge that helps most
	FCurveSearchResult SearchTowardCurve(const FDungeonTuning& StartTuning, const TArray<FTuningKnob>& Knobs, int32 PlayersPerTry, int32 MaxTries, int32 PlayerTypeIndex = 0);

	// One line per knob that moved
	TArray<FString> DescribeChanges(const FDungeonTuning& Before, const FDungeonTuning& After, const TArray<FTuningKnob>& Knobs);
}
