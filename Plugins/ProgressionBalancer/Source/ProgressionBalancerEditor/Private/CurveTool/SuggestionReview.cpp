#include "SuggestionReview.h"


TArray<FReviewRow> SuggestionReview::BuildRows(const TArray<FLevelSummary>& Before, const TArray<FLevelSummary>& After)
{
	TArray<FReviewRow> Rows;


	int SmallerListCount = FMath::Min(Before.Num(), After.Num());
	for (int i = 0; i < SmallerListCount; i++)
	{
		bool OnTargetBefore = Before[i].Verdict == ELevelVerdict::OnTarget;
		bool OnTargetAfter = After[i].Verdict == ELevelVerdict::OnTarget;

		FReviewRow Row;
		Row.LevelIndex = Before[i].LevelIndex;
		Row.TargetChallenge = Before[i].TargetChallenge;
		Row.ChallengeBefore = Before[i].AverageChallenge;
		Row.ChallengeAfter = After[i].AverageChallenge;
		Row.UnluckyBefore = Before[i].UnluckyChallenge;
		Row.UnluckyAfter = After[i].UnluckyChallenge;
		Row.QuitBefore = Before[i].QuitRate;
		Row.QuitAfter = After[i].QuitRate;
		Row.PlayersBefore = Before[i].PlayersWhoArrived;
		Row.PlayersAfter = After[i].PlayersWhoArrived;
		Row.bQuitRateIncreased = Row.PlayersBefore > 0 && Row.PlayersAfter > 0 &&
			FMath::RoundToInt(Row.QuitAfter * 1000.0f) > FMath::RoundToInt(Row.QuitBefore * 1000.0f);
		Row.VerdictBefore = Before[i].Verdict;
		Row.VerdictAfter = After[i].Verdict;

		Row.bIsSideEffect = OnTargetBefore && !OnTargetAfter ? true : false;
		Rows.Add(Row);
	}

	return Rows;
}
