#include "SuggestionReview.h"

TArray<FReviewRow> SuggestionReview::BuildRows(const TArray<FLevelSummary>& Before, const TArray<FLevelSummary>& After)
{
	TArray<FReviewRow> Rows;

	const int32 LevelCount = FMath::Min(Before.Num(), After.Num());
	for (int32 LevelIndex = 0; LevelIndex < LevelCount; ++LevelIndex)
	{
		const FLevelSummary& BeforeSummary = Before[LevelIndex];
		const FLevelSummary& AfterSummary = After[LevelIndex];
		const bool bOnTargetBefore = BeforeSummary.Verdict == ELevelVerdict::OnTarget;
		const bool bOnTargetAfter = AfterSummary.Verdict == ELevelVerdict::OnTarget;

		FReviewRow Row;
		Row.LevelIndex = BeforeSummary.LevelIndex;
		Row.TargetChallenge = BeforeSummary.TargetChallenge;
		Row.ChallengeBefore = BeforeSummary.AverageChallenge;
		Row.ChallengeAfter = AfterSummary.AverageChallenge;
		Row.UnluckyBefore = BeforeSummary.UnluckyChallenge;
		Row.UnluckyAfter = AfterSummary.UnluckyChallenge;
		Row.QuitBefore = BeforeSummary.QuitRate;
		Row.QuitAfter = AfterSummary.QuitRate;
		Row.PlayersBefore = BeforeSummary.PlayersWhoArrived;
		Row.PlayersAfter = AfterSummary.PlayersWhoArrived;
		Row.bQuitRateIncreased = Row.PlayersBefore > 0 && Row.PlayersAfter > 0 &&
			FMath::RoundToInt(Row.QuitAfter * 1000.0f) > FMath::RoundToInt(Row.QuitBefore * 1000.0f);
		Row.VerdictBefore = BeforeSummary.Verdict;
		Row.VerdictAfter = AfterSummary.Verdict;

		Row.bIsSideEffect = bOnTargetBefore && !bOnTargetAfter;
		Rows.Add(Row);
	}

	return Rows;
}
