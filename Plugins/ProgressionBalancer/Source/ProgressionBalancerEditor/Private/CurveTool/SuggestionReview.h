#pragma once

#include "DungeonSimulator.h"

// One level, before and after a suggestion
struct FReviewRow
{
	int32 LevelIndex = 0;
	float TargetChallenge = 0.0f;
	float ChallengeBefore = 0.0f;
	float ChallengeAfter = 0.0f;
	float UnluckyBefore = 0.0f;
	float UnluckyAfter = 0.0f;
	float QuitBefore = 0.0f;
	float QuitAfter = 0.0f;
	int32 PlayersBefore = 0;
	int32 PlayersAfter = 0;
	bool bIsComparison = true;
	bool bQuitRateIncreased = false;
	ELevelVerdict VerdictBefore = ELevelVerdict::OnTarget;
	ELevelVerdict VerdictAfter = ELevelVerdict::OnTarget;

	// Was on target, and now it is not
	bool bIsSideEffect = false;
};

namespace SuggestionReview
{
	// Both lists need one entry per level, in order
	TArray<FReviewRow> BuildRows(const TArray<FLevelSummary>& Before, const TArray<FLevelSummary>& After);
}
