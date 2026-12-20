#include "../CurveSearch.h"
#include "../DungeonSimulator.h"
#include "../FightMath.h"
#include "../SCurveChart.h"
#include "../SimulatedPlayer.h"
#include "../SuggestionReview.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Use deterministic sample data
namespace
{
	constexpr EAutomationTestFlags CheckFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	const FDungeonGear& FindGear(const FDungeonTuning& Tuning, FName GearName)
	{
		const FDungeonGear* Gear = Tuning.Gear.FindByPredicate([GearName](const FDungeonGear& Candidate)
		{
			return Candidate.Name == GearName;
		});

		check(Gear != nullptr);

		return *Gear;
	}

	TArray<FLevelSummary> SummarizeType(const FDungeonTuning& Tuning, int32 TypeIndex, int32 PlayerCount)
	{
		const TArray<FPlayerLevelResult> Results = DungeonSimulator::SimulateManyPlayers(Tuning, Tuning.PlayerTypes[TypeIndex], PlayerCount);

		return DungeonSimulator::SummarizeLevels(Tuning, Results);
	}

	FLevelSummary MakeSummary(int32 LevelIndex, float Target, float Average, ELevelVerdict Verdict)
	{
		FLevelSummary Summary;
		Summary.LevelIndex = LevelIndex;
		Summary.TargetChallenge = Target;
		Summary.AverageChallenge = Average;
		Summary.Verdict = Verdict;

		return Summary;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolFightCheck, "ProgressionBalancer.Combat.FightCost", CheckFlags)
bool FCurveToolFightCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	const FDungeonLevel& LevelTwo = Tuning.Levels[1];
	const FDungeonEnemy& Boar = *Tuning.FindEnemy(TEXT("Boar"));
	const FDungeonEnemy& Rats = *Tuning.FindEnemy(TEXT("Rats"));
	const FDungeonEnemy& Shellback = *Tuning.FindEnemy(TEXT("Shellback"));
	const FDungeonGear& Axe = FindGear(Tuning, TEXT("Stone Axe"));
	const FDungeonGear& Net = FindGear(Tuning, TEXT("Net"));
	const FDungeonGear& Padding = FindGear(Tuning, TEXT("Bark Padding"));

	TestNearlyEqual(TEXT("One boar, no defence (swings, seconds, hit)"), FightMath::GetFightCost(Boar, LevelTwo, Axe, nullptr), 31.5f, 0.05f);
	TestNearlyEqual(TEXT("Four rats, no defence (the 4 + 3 + 2 + 1 part)"), FightMath::GetFightCost(Rats, LevelTwo, Axe, nullptr), 40.0f, 0.05f);
	TestNearlyEqual(TEXT("Shellback, no defence (the armor part)"), FightMath::GetFightCost(Shellback, LevelTwo, Axe, nullptr), 35.0f, 0.05f);
	TestNearlyEqual(TEXT("One boar with a net"), FightMath::GetFightCost(Boar, LevelTwo, Axe, &Net), 20.7f, 0.05f);
	TestNearlyEqual(TEXT("One boar with padding"), FightMath::GetFightCost(Boar, LevelTwo, Axe, &Padding), 28.0f, 0.05f);
	TestNearlyEqual(TEXT("Four rats with padding"), FightMath::GetFightCost(Rats, LevelTwo, Axe, &Padding), 30.0f, 0.05f);

	// A giant net can't give health back
	FDungeonGear GiantNet = Net;
	GiantNet.SecondsHeld = 1000.0f;
	TestNearlyEqual(TEXT("Seconds of attacks never go below 0"), FightMath::GetFightCost(Boar, LevelTwo, Axe, &GiantNet), 0.0f, 0.05f);

	// Huge armor still takes 1 damage a swing
	FDungeonEnemy Tank = Boar;
	Tank.Armor = 1000;
	TestNearlyEqual(TEXT("A swing always does at least 1 damage"), FightMath::GetFightCost(Tank, LevelTwo, Axe, nullptr), 238.5f, 0.05f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolTripCostCheck, "ProgressionBalancer.Combat.TripCost", CheckFlags)
bool FCurveToolTripCostCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	const FDungeonGear& SharpRock = FindGear(Tuning, TEXT("Sharp Rock"));

	TestNearlyEqual(TEXT("Level 1 trip with a Sharp Rock"), FightMath::GetTripCost(Tuning, Tuning.Levels[0], SharpRock, nullptr), 98.67f, 0.05f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolCraftingCheck, "ProgressionBalancer.Player.Crafting", CheckFlags)
bool FCurveToolCraftingCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	FSimulatedPlayer Player(Tuning, Tuning.PlayerTypes[0], 1);

	// Everyone starts with 2 branch, 2 rock, 1 rope
	TestTrue(TEXT("Can afford 2 rock"), Player.CanAfford({ { TEXT("Rock"), 2 } }));
	TestFalse(TEXT("Can't afford 3 rock"), Player.CanAfford({ { TEXT("Rock"), 3 } }));
	TestFalse(TEXT("Can't afford 1 rock and 1 iron"), Player.CanAfford({ { TEXT("Rock"), 1 }, { TEXT("Iron"), 1 } }));

	Player.CraftAtCamp(Tuning.Levels[0]);
	TestTrue(TEXT("Crafted the Sharp Rock for level 1"), Player.OwnsGear(TEXT("Sharp Rock")));
	TestEqual(TEXT("Paid 2 rock for it"), Player.GetMaterialCount(TEXT("Rock")), 0);
	TestEqual(TEXT("Kept the rope"), Player.GetMaterialCount(TEXT("Rope")), 1);

	const FGearKit Kit = Player.PickBestKit(Tuning.Levels[0]);

	if (TestNotNull(TEXT("Picked a weapon"), Kit.Weapon))
	{
		TestEqual(TEXT("Wears the Sharp Rock"), Kit.Weapon->Name, FName(TEXT("Sharp Rock")));
	}

	TestNearlyEqual(TEXT("Arrival challenge on level 1"), Player.GetArrivalChallenge(Tuning.Levels[0]), 0.822f, 0.005f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolTripCheck, "ProgressionBalancer.Player.Trip", CheckFlags)
bool FCurveToolTripCheck::RunTest(const FString& Parameters)
{
	// So strong that nothing can stop them
	FDungeonTuning EasyTuning = DungeonSamples::MakeDraftTuning();
	EasyTuning.MaxHealth = 100000;
	FSimulatedPlayer StrongPlayer(EasyTuning, EasyTuning.PlayerTypes[0], 1);
	TestTrue(TEXT("A huge health bar clears the level"), StrongPlayer.TakeTrip(EasyTuning.Levels[0]) == ETripResult::Cleared);
	TestEqual(TEXT("Five rooms bring home 5 branch on top of 2"), StrongPlayer.GetMaterialCount(TEXT("Branch")), 7);

	// So weak that the first fight ends it
	FDungeonTuning DeadlyTuning = DungeonSamples::MakeDraftTuning();
	DeadlyTuning.MaxHealth = 1;
	DeadlyTuning.StartingHeals = 0;
	FSimulatedPlayer WeakPlayer(DeadlyTuning, DeadlyTuning.PlayerTypes[0], 1);
	TestTrue(TEXT("One health dies"), WeakPlayer.TakeTrip(DeadlyTuning.Levels[0]) == ETripResult::Died);
	TestEqual(TEXT("Dying loses the bag"), WeakPlayer.GetMaterialCount(TEXT("Branch")), 2);

	// So careful that one room is enough
	FDungeonTuning CarefulTuning = DungeonSamples::MakeDraftTuning();
	CarefulTuning.MaxHealth = 1000;
	CarefulTuning.PlayerTypes[0].Caution = 1000.0f;
	FSimulatedPlayer CarefulPlayer(CarefulTuning, CarefulTuning.PlayerTypes[0], 1);
	TestTrue(TEXT("A very careful player goes home"), CarefulPlayer.TakeTrip(CarefulTuning.Levels[0]) == ETripResult::WentHome);
	TestEqual(TEXT("Going home after one room keeps 1 branch"), CarefulPlayer.GetMaterialCount(TEXT("Branch")), 3);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolJourneyCheck, "ProgressionBalancer.Simulation.Journey", CheckFlags)
bool FCurveToolJourneyCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	const TArray<FPlayerLevelResult> Journey = DungeonSimulator::SimulateOnePlayer(Tuning, Tuning.PlayerTypes[0], 1);
	const TArray<FPlayerLevelResult> SameJourney = DungeonSimulator::SimulateOnePlayer(Tuning, Tuning.PlayerTypes[0], 1);

	if (!TestTrue(TEXT("Reached at least one level"), Journey.Num() > 0)) return false;
	if (!TestEqual(TEXT("The same seed gives the same journey"), SameJourney.Num(), Journey.Num())) return false;

	for (int32 LevelIndex = 0; LevelIndex < Journey.Num(); ++LevelIndex)
	{
		const FPlayerLevelResult& Result = Journey[LevelIndex];
		const bool bIsLastLevel = LevelIndex == Journey.Num() - 1;
		TestEqual(TEXT("Levels come in order"), Result.LevelIndex, LevelIndex);
		TestTrue(TEXT("Took 1 to 12 trips"), Result.Trips >= 1 && Result.Trips <= Tuning.MaxTrips);
		TestEqual(TEXT("The same seed takes the same trips"), SameJourney[LevelIndex].Trips, Result.Trips);
		TestTrue(TEXT("Only the last level can be uncleared"), Result.bClearedLevel || bIsLastLevel);
	}

	// Nobody survives this one
	FDungeonTuning DeadlyTuning = Tuning;
	DeadlyTuning.MaxHealth = 1;
	DeadlyTuning.StartingHeals = 0;
	const TArray<FPlayerLevelResult> ShortJourney = DungeonSimulator::SimulateOnePlayer(DeadlyTuning, DeadlyTuning.PlayerTypes[0], 1);

	if (TestEqual(TEXT("Quitting stops the journey"), ShortJourney.Num(), 1))
	{
		TestEqual(TEXT("They quit after 12 trips"), ShortJourney[0].Trips, 12);
		TestEqual(TEXT("All 12 were deaths"), ShortJourney[0].Deaths, 12);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolSummaryCheck, "ProgressionBalancer.Simulation.Summary", CheckFlags)
bool FCurveToolSummaryCheck::RunTest(const FString& Parameters)
{
	// Two players on level 1, and one gives up
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	FPlayerLevelResult Winner;
	Winner.ArrivalChallenge = 1.0f;
	Winner.Trips = 1;
	Winner.bClearedFirstTrip = true;
	Winner.bClearedLevel = true;

	FPlayerLevelResult Quitter;
	Quitter.ArrivalChallenge = 1.4f;
	Quitter.Trips = 12;

	const TArray<FLevelSummary> Summaries = DungeonSimulator::SummarizeLevels(Tuning, { Winner, Quitter });

	if (!TestEqual(TEXT("One summary per level, even empty ones"), Summaries.Num(), 5)) return false;

	TestEqual(TEXT("Two players arrived"), Summaries[0].PlayersWhoArrived, 2);
	TestNearlyEqual(TEXT("Average of 1.0 and 1.4"), Summaries[0].AverageChallenge, 1.2f, 0.001f);
	TestNearlyEqual(TEXT("Target comes from the level"), Summaries[0].TargetChallenge, 0.8f, 0.001f);
	TestNearlyEqual(TEXT("Half cleared on the first try"), Summaries[0].FirstTripClearRate, 0.5f, 0.001f);
	TestNearlyEqual(TEXT("Half quit"), Summaries[0].QuitRate, 0.5f, 0.001f);
	TestTrue(TEXT("1.2 against a target of 0.8 is too hard"), Summaries[0].Verdict == ELevelVerdict::TooHard);

	const TArray<FLevelSummary> KnownGaps = { MakeSummary(0, 1.0f, 1.3f, ELevelVerdict::TooHard), MakeSummary(1, 1.0f, 0.6f, ELevelVerdict::TooEasy) };
	TestNearlyEqual(TEXT("Gaps of 0.3 and -0.4 are 0.354 from the curve"), DungeonSimulator::GetDistanceFromCurve(KnownGaps), 0.3536f, 0.001f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolManyPlayersCheck, "ProgressionBalancer.Simulation.ManyPlayers", CheckFlags)
bool FCurveToolManyPlayersCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	const TArray<FLevelSummary> Summaries = SummarizeType(Tuning, 0, 2000);

	if (!TestEqual(TEXT("One summary per level"), Summaries.Num(), 5)) return false;

	TestEqual(TEXT("All 2000 players reach level 1"), Summaries[0].PlayersWhoArrived, 2000);

	// Reference results for fixed seeds
	const float ExpectedChallenge[] = { 0.82f, 0.85f, 1.00f, 1.01f, 1.12f };
	const float ExpectedFirstTry[] = { 0.98f, 0.88f, 0.56f, 0.55f, 0.47f };

	for (int32 LevelIndex = 0; LevelIndex < Summaries.Num(); ++LevelIndex)
	{
		const FLevelSummary& Summary = Summaries[LevelIndex];
		TestNearlyEqual(*FString::Printf(TEXT("Level %d average challenge"), LevelIndex + 1), Summary.AverageChallenge, ExpectedChallenge[LevelIndex], 0.04f);
		TestNearlyEqual(*FString::Printf(TEXT("Level %d first try clears"), LevelIndex + 1), Summary.FirstTripClearRate, ExpectedFirstTry[LevelIndex], 0.07f);
		TestTrue(*FString::Printf(TEXT("Level %d is on target"), LevelIndex + 1), Summary.Verdict == ELevelVerdict::OnTarget);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolSearchCheck, "ProgressionBalancer.Search.BoundedOptimization", CheckFlags)
bool FCurveToolSearchCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning BenchmarkTuning = DungeonSamples::MakeBenchmarkTuning();
	const TArray<FTuningKnob> Knobs = DungeonSamples::MakeBenchmarkKnobs();
	const float StartDistance = CurveSearch::ScoreTuning(BenchmarkTuning, 1000);

	TestNearlyEqual(TEXT("Benchmark starts about 0.117 from the curve"), StartDistance, 0.117f, 0.02f);

	const FCurveSearchResult Result = CurveSearch::SearchTowardCurve(BenchmarkTuning, Knobs, 1000, 200);

	TestTrue(TEXT("Counted its tries"), Result.Tries > 0 && Result.Tries <= 200);
	TestNearlyEqual(TEXT("Start distance was recorded"), Result.StartDistance, StartDistance, 0.001f);
	TestNearlyEqual(TEXT("Best distance belongs to the best tuning"), CurveSearch::ScoreTuning(Result.BestTuning, 1000), Result.BestDistance, 0.001f);
	TestTrue(*FString::Printf(TEXT("Optimized curve distance below 0.08 (actual: %.3f)"), Result.BestDistance), Result.BestDistance < 0.08f && Result.BestDistance > 0.0f);

	for (const FTuningKnob& Knob : Knobs)
	{
		const int32 Value = TuningKnobs::GetValue(Result.BestTuning, Knob);
		TestTrue(*FString::Printf(TEXT("%s stayed inside its limits"), *Knob.GetLabel()), Value >= Knob.Minimum && Value <= Knob.Maximum);
	}

	// Enforce the search budget
	const FCurveSearchResult ShortSearch = CurveSearch::SearchTowardCurve(BenchmarkTuning, Knobs, 50, 2);
	TestEqual(TEXT("Stops at the try limit"), ShortSearch.Tries, 2);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolChartCheck, "ProgressionBalancer.Editor.ChartPoints", CheckFlags)
bool FCurveToolChartCheck::RunTest(const FString& Parameters)
{
	const FVector2f ChartSize(400.0f, 200.0f);
	const FVector2f BottomLeft = SCurveChart::GetPointOnChart(0, 5, 0.0f, 1.6f, ChartSize);
	const FVector2f TopRight = SCurveChart::GetPointOnChart(4, 5, 1.6f, 1.6f, ChartSize);
	const FVector2f Middle = SCurveChart::GetPointOnChart(2, 5, 0.8f, 1.6f, ChartSize);

	TestTrue(TEXT("Level 1 at zero is bottom left (0, 200)"), BottomLeft.Equals(FVector2f(0.0f, 200.0f), 0.1f));
	TestTrue(TEXT("Level 5 at the highest is top right (400, 0)"), TopRight.Equals(FVector2f(400.0f, 0.0f), 0.1f));
	TestTrue(TEXT("Level 3 halfway up is the middle (200, 100)"), Middle.Equals(FVector2f(200.0f, 100.0f), 0.1f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolReviewCheck, "ProgressionBalancer.Editor.SideEffects", CheckFlags)
bool FCurveToolReviewCheck::RunTest(const FString& Parameters)
{
	const TArray<FLevelSummary> Before = { MakeSummary(0, 0.8f, 0.8f, ELevelVerdict::OnTarget), MakeSummary(1, 1.0f, 1.3f, ELevelVerdict::TooHard) };
	const TArray<FLevelSummary> After = { MakeSummary(0, 0.8f, 0.6f, ELevelVerdict::TooEasy), MakeSummary(1, 1.0f, 1.0f, ELevelVerdict::OnTarget) };
	const TArray<FReviewRow> Rows = SuggestionReview::BuildRows(Before, After);

	if (!TestEqual(TEXT("One row per level"), Rows.Num(), 2)) return false;

	TestTrue(TEXT("Level 1 was fine and broke, so it is a side effect"), Rows[0].bIsSideEffect);
	TestFalse(TEXT("Level 2 got fixed, so it is not"), Rows[1].bIsSideEffect);
	TestNearlyEqual(TEXT("Before value"), Rows[1].ChallengeBefore, 1.3f, 0.001f);
	TestNearlyEqual(TEXT("After value"), Rows[1].ChallengeAfter, 1.0f, 0.001f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolPlayerTypesCheck, "ProgressionBalancer.Player.Archetypes", CheckFlags)
bool FCurveToolPlayerTypesCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	const TArray<FLevelSummary> Chaser = SummarizeType(Tuning, 1, 2000);
	const TArray<FLevelSummary> Loyalist = SummarizeType(Tuning, 2, 2000);

	if (!TestEqual(TEXT("Chasers have 5 levels"), Chaser.Num(), 5)) return false;
	if (!TestEqual(TEXT("Loyalists have 5 levels"), Loyalist.Num(), 5)) return false;

	TestNearlyEqual(TEXT("Chasers struggle on level 1"), Chaser[0].AverageChallenge, 1.15f, 0.04f);
	TestNearlyEqual(TEXT("Chasers struggle on level 4"), Chaser[3].AverageChallenge, 1.24f, 0.05f);
	TestNearlyEqual(TEXT("Loyalists struggle on level 3"), Loyalist[2].AverageChallenge, 1.38f, 0.06f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolRandomWorldCheck, "ProgressionBalancer.Simulation.RandomWorld", CheckFlags)
bool FCurveToolRandomWorldCheck::RunTest(const FString& Parameters)
{
	FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	Tuning.MixVariety = 0.6f;

	const FDungeonTuning FirstWorld = DungeonSimulator::RollRandomWorld(Tuning, 1);
	const FDungeonTuning SameWorld = DungeonSimulator::RollRandomWorld(Tuning, 1);
	const FDungeonTuning OtherWorld = DungeonSimulator::RollRandomWorld(Tuning, 2);
	const float FirstRats = FirstWorld.Levels[2].EnemyMix[TEXT("Rats")];

	TestNearlyEqual(TEXT("The same seed gives the same world"), SameWorld.Levels[2].EnemyMix[TEXT("Rats")], FirstRats, 0.0001f);
	TestNotEqual(TEXT("A different seed gives a different world"), OtherWorld.Levels[2].EnemyMix[TEXT("Rats")], FirstRats);

	for (const FDungeonLevel& Level : FirstWorld.Levels)
	{
		float Total = 0.0f;

		for (const TPair<FName, float>& Entry : Level.EnemyMix)
		{
			Total += Entry.Value;
		}

		TestNearlyEqual(TEXT("Enemy chances still add up to 1"), Total, 1.0f, 0.001f);
	}

	const TArray<FLevelSummary> Summaries = SummarizeType(Tuning, 0, 1000);

	if (TestEqual(TEXT("Five levels"), Summaries.Num(), 5))
	{
		TestTrue(TEXT("Unlucky players have it harder than average on level 3"), Summaries[2].UnluckyChallenge > Summaries[2].AverageChallenge);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolChestCheck, "ProgressionBalancer.Player.ChestLoot", CheckFlags)
bool FCurveToolChestCheck::RunTest(const FString& Parameters)
{
	FDungeonTuning Tuning = DungeonSamples::MakeDraftTuning();
	Tuning.MaxHealth = 100000;
	Tuning.ChestChance = 1.0f;
	FSimulatedPlayer Player(Tuning, Tuning.PlayerTypes[0], 1);
	Player.TakeTrip(Tuning.Levels[2]);

	int32 RightTierCount = 0;
	int32 WrongTierCount = 0;

	for (const FDungeonGear& Gear : Tuning.Gear)
	{
		if (Gear.Tier == 0 || !Player.OwnsGear(Gear.Name))
		{
			continue;
		}

		if (Gear.Tier == Tuning.Levels[2].GearTier)
		{
			RightTierCount += 1;
		}
		else
		{
			WrongTierCount += 1;
		}
	}

	TestTrue(TEXT("Five sure chests bring home tier 2 gear"), RightTierCount > 0);
	TestEqual(TEXT("And nothing from another tier"), WrongTierCount, 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCurveToolDemoReadinessCheck, "ProgressionBalancer.ValidationAndCohort", CheckFlags)
bool FCurveToolDemoReadinessCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Draft = DungeonSamples::MakeDraftTuning();
	TestTrue(TEXT("Draft tuning is valid"), Draft.GetValidationError().IsEmpty());
	TestTrue(TEXT("Draft knobs are valid"), TuningKnobs::GetValidationError(Draft, DungeonSamples::MakeDraftKnobs()).IsEmpty());

	FDungeonTuning NoWeapon = Draft;
	NoWeapon.Gear.RemoveAll([](const FDungeonGear& Gear)
	{
		return Gear.Tier == 0 && Gear.Slot == EGearSlot::Weapon;
	});
	TestFalse(TEXT("Missing starting weapon is rejected"), NoWeapon.GetValidationError().IsEmpty());

	FDungeonTuning BadMix = Draft;
	BadMix.Levels[0].EnemyMix.Empty();
	TestFalse(TEXT("Empty enemy mix is rejected"), BadMix.GetValidationError().IsEmpty());

	FLevelSummary Before = MakeSummary(0, 1.0f, 1.0f, ELevelVerdict::OnTarget);
	Before.PlayersWhoArrived = 100;
	Before.QuitRate = 0.16f;
	FLevelSummary After = Before;
	After.QuitRate = 0.19f;
	const TArray<FReviewRow> Rows = SuggestionReview::BuildRows({Before}, {After});
	TestTrue(TEXT("Quit increase is visible even when the curve stays on target"), Rows[0].bQuitRateIncreased);
	TestFalse(TEXT("The curve itself stayed on target"), Rows[0].bIsSideEffect);

	const float Expected = DungeonSimulator::GetDistanceFromCurve(SummarizeType(Draft, 1, 100));
	const float ChaserScore = CurveSearch::ScoreTuning(Draft, 100, 1);
	TestNearlyEqual(TEXT("Search scores the selected cohort"), ChaserScore, Expected, 0.0001f);
	const FCurveSearchResult Search = CurveSearch::SearchTowardCurve(Draft, {}, 100, 1, 1);
	TestNearlyEqual(TEXT("Search starts at the selected cohort's score"), Search.StartDistance, Expected, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExpandedDungeonCheck, "ProgressionBalancer.ExpandedDataset", CheckFlags)
bool FExpandedDungeonCheck::RunTest(const FString& Parameters)
{
	const FDungeonTuning Tuning = DungeonSamples::MakeExpandedTuning();
	const TArray<FTuningKnob> Knobs = DungeonSamples::MakeExpandedKnobs();

	TestTrue(TEXT("Expanded tuning validates"), Tuning.GetValidationError().IsEmpty());
	TestTrue(TEXT("Expanded knobs validate"), TuningKnobs::GetValidationError(Tuning, Knobs).IsEmpty());
	TestEqual(TEXT("Ten levels"), Tuning.Levels.Num(), 10);
	TestEqual(TEXT("Seven enemy types"), Tuning.Enemies.Num(), 7);
	TestEqual(TEXT("Twenty-six gear items"), Tuning.Gear.Num(), 26);
	TestEqual(TEXT("Four player types"), Tuning.PlayerTypes.Num(), 4);
	TestTrue(TEXT("World variation enabled"), Tuning.MixVariety > 0.0f);
	TestTrue(TEXT("Chest drops enabled"), Tuning.ChestChance > 0.0f);

	for (int32 Index = 0; Index < Tuning.PlayerTypes.Num(); ++Index)
	{
		const TArray<FLevelSummary> Summaries = SummarizeType(Tuning, Index, 200);
		TestEqual(TEXT("Expanded summaries cover ten levels"), Summaries.Num(), 10);
		if (Summaries.Num() != 10)
		{
			continue;
		}
		TestTrue(TEXT("Players make it to the final depth"), Summaries.Last().PlayersWhoArrived > 0);
		AddInfo(FString::Printf(TEXT("%s: %d/%d reach level 10; curve distance %.3f."),
			*Tuning.PlayerTypes[Index].Name.ToString(), Summaries.Last().PlayersWhoArrived, 200,
			DungeonSimulator::GetDistanceFromCurve(Summaries)));
	}

	const FCurveSearchResult Search = CurveSearch::SearchTowardCurve(Tuning, Knobs, 100, 80);
	TestTrue(TEXT("Expanded bounded search improves the curve"), Search.BestDistance < Search.StartDistance);
	AddInfo(FString::Printf(TEXT("Expanded search: %.3f to %.3f in %d tries (%.2f seconds)."),
		Search.StartDistance, Search.BestDistance, Search.Tries, Search.Seconds));
	return true;
}

#endif
