#pragma once

#include "SuggestionReview.h"
#include "CurveSearch.h"
#include "Async/Future.h"
#include "EditorUndoClient.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class SCurveChart;
class STextBlock;
class IDetailsView;
struct FAssetData;

class SCurveToolWindow : public SCompoundWidget, public FEditorUndoClient
{
public:
	SLATE_BEGIN_ARGS(SCurveToolWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SCurveToolWindow() override;

private:
	// Settings and simulation controls
	TSharedRef<SWidget> MakeSettingsPanel();
	TSharedRef<SWidget> MakeSampleMenu();
	void SelectSample(FName Preset);
	void SelectAsset(const FAssetData& AssetData);
	void SetTuningAsset(UDungeonTuningAsset* Asset, FName Preset);
	FText GetSampleName() const;
	FString GetAssetPath() const;
	TSharedRef<SWidget> MakeButtonRow();
	TSharedRef<SWidget> MakePlayerMenu();
	FText GetSelectedPlayerName() const;
	void SelectPlayerType(int32 Index);
	void RefreshPlayerSelection();
	bool CheckInputs(bool bSearching);
	FReply OnRunClicked();
	FReply OnSuggestClicked();
	bool CanEditTuning() const;
	EActiveTimerReturnType PollSearch(double InCurrentTime, float InDeltaTime);
	void UpdateSearchFeedback();
	bool SearchInputsStillMatch() const;

	struct FSearchInputs
	{
		FDungeonTuning Tuning;
		TArray<FTuningKnob> Knobs;
		int32 PlayersPerTry = 0;
		int32 MaxTries = 0;
		int32 PlayerTypeIndex = 0;
	};

	struct FSearchWorkResult
	{
		FCurveSearchResult SearchResult;
		TArray<FLevelSummary> BeforeSummaries;
		TArray<FLevelSummary> AfterSummaries;
		TArray<FString> Changes;
	};

	void ShowSearchResult(const FSearchWorkResult& WorkResult);

	void UpdateChart(const TArray<FLevelSummary>& Before, const TArray<FLevelSummary>& After);

	// Proposal review and application
	TSharedRef<SWidget> MakeReviewList();
	TSharedRef<ITableRow> MakeReviewRow(TSharedPtr<FReviewRow> Row, const TSharedRef<STableViewBase>& OwnerTable);
	FReply OnAcceptClicked();
	bool HasSuggestion() const;
	void ClearSuggestion();
	void ShowCurrentReview(const TArray<FLevelSummary>& Summaries);
	void ShowCurrentResults(const FText& Heading);
	void SetFeedback(const FText& Title, const FText& Detail, const FLinearColor& Color);
	void OnSettingsChanged(const FPropertyChangedEvent& Event);

	virtual bool MatchesContext(const FTransactionContext& Context,
		const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const override;
	virtual void PostUndo(bool bSuccess) override;
	virtual void PostRedo(bool bSuccess) override;

	TArray<FLevelSummary> SimulateAndSummarize(const FDungeonTuning& Tuning) const;

	// Keep the tuning asset alive in Slate
	TStrongObjectPtr<UDungeonTuningAsset> TuningAsset;
	TSharedPtr<IDetailsView> SettingsDetails;
	FName ActivePreset = TEXT("Expanded");

	TSharedPtr<STextBlock> FeedbackTitleText;
	TSharedPtr<STextBlock> FeedbackDetailText;
	TSharedPtr<STextBlock> ResultsText;
	TSharedPtr<SCurveChart> Chart;
	TSharedPtr<SListView<TSharedPtr<FReviewRow>>> ReviewList;
	TArray<TSharedPtr<FReviewRow>> ReviewRows;
	TOptional<FDungeonTuning> SuggestedTuning;
	FSearchInputs SearchInputs;
	TFuture<FSearchWorkResult> SearchFuture;
	double SearchStartedAt = 0.0;
	bool bSearchInvalidated = false;
	int32 SelectedPlayerTypeIndex = 0;
};
