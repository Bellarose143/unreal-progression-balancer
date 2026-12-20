#include "SCurveToolWindow.h"
#include "Async/Async.h"
#include "Editor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Misc/TransactionObjectEvent.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyCustomizationHelpers.h"
#include "AssetRegistry/AssetData.h"
#include "SCurveChart.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "CurveTool"

namespace
{
	const FLinearColor NeutralColor(0.76f, 0.82f, 0.90f);
	const FLinearColor SuccessColor(0.25f, 0.80f, 0.64f);
	const FLinearColor WarningColor(1.0f, 0.50f, 0.20f);
	const FLinearColor MutedColor(0.60f, 0.66f, 0.75f);

	class SCurveReviewRow : public SMultiColumnTableRow<TSharedPtr<FReviewRow>>
	{
	public:
		SLATE_BEGIN_ARGS(SCurveReviewRow) {}
			SLATE_ARGUMENT(TSharedPtr<FReviewRow>, Row)
			SLATE_ARGUMENT(FName, LevelName)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable)
		{
			Row = InArgs._Row;
			LevelName = InArgs._LevelName;
			SMultiColumnTableRow<TSharedPtr<FReviewRow>>::Construct(
				FTableRowArgs().Padding(FMargin(0.0f)), OwnerTable);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			FString Text;
			FLinearColor Color = NeutralColor;

			if (ColumnName == "Level")
			{
				Text = LevelName.IsNone() ? FString::Printf(TEXT("Level %d"), Row->LevelIndex + 1) :
					FString::Printf(TEXT("L%d %s"), Row->LevelIndex + 1, *LevelName.ToString());
			}
			else if (ColumnName == "Target")
			{
				Text = FString::Printf(TEXT("%.2f"), Row->TargetChallenge);
				Color = MutedColor;
			}
			else if (ColumnName == "Before")
			{
				Text = Row->PlayersBefore > 0 ? FString::Printf(TEXT("%.2f"), Row->ChallengeBefore) : TEXT("-");
			}
			else if (ColumnName == "After")
			{
				Text = Row->bIsComparison && Row->PlayersAfter > 0 ? FString::Printf(TEXT("%.2f"), Row->ChallengeAfter) : TEXT("-");
				Color = Row->bIsSideEffect ? WarningColor : SuccessColor;
			}
			else if (ColumnName == "Change")
			{
				const float Difference = Row->ChallengeAfter - Row->ChallengeBefore;
				Text = Row->bIsComparison && Row->PlayersBefore > 0 && Row->PlayersAfter > 0 ?
					FString::Printf(TEXT("%+.2f"), Difference) : TEXT("-");
			}
			else if (ColumnName == "Arrivals")
			{
				Text = Row->bIsComparison ? FString::Printf(TEXT("%d \u2192 %d"), Row->PlayersBefore, Row->PlayersAfter) :
					FString::FromInt(Row->PlayersBefore);
				if (Row->bIsComparison && Row->PlayersAfter < Row->PlayersBefore)
				{
					Color = WarningColor;
				}
			}
			else if (ColumnName == "P90")
			{
				const FString Before = Row->PlayersBefore > 0 ? FString::Printf(TEXT("%.2f"), Row->UnluckyBefore) : TEXT("-");
				const FString After = Row->PlayersAfter > 0 ? FString::Printf(TEXT("%.2f"), Row->UnluckyAfter) : TEXT("-");
				Text = Row->bIsComparison ? FString::Printf(TEXT("%s \u2192 %s"), *Before, *After) : Before;
			}
			else if (ColumnName == "Quit")
			{
				const FString Before = Row->PlayersBefore > 0 ? FString::Printf(TEXT("%.1f%%"), Row->QuitBefore * 100.0f) : TEXT("-");
				const FString After = Row->PlayersAfter > 0 ? FString::Printf(TEXT("%.1f%%"), Row->QuitAfter * 100.0f) : TEXT("-");
				Text = Row->bIsComparison ? FString::Printf(TEXT("%s \u2192 %s"), *Before, *After) : Before;
				if (Row->bQuitRateIncreased || (!Row->bIsComparison && Row->QuitAfter >= 0.0005f))
				{
					Color = WarningColor;
				}
			}
			else if (ColumnName == "Result")
			{
				const FString BeforeVerdict = DungeonSimulator::GetVerdictText(Row->VerdictBefore);
				const FString AfterVerdict = DungeonSimulator::GetVerdictText(Row->VerdictAfter);

				Text = Row->bIsComparison ? FString::Printf(TEXT("%s to %s"), *BeforeVerdict, *AfterVerdict) : BeforeVerdict;
				if (Row->PlayersBefore == 0 && Row->PlayersAfter == 0)
				{
					Text = TEXT("No arrivals");
				}

				if (Row->bIsSideEffect)
				{
					Text = FString::Printf(TEXT("SIDE EFFECT  |  %s"), *Text);
					Color = WarningColor;
				}
				else if (Row->VerdictAfter == ELevelVerdict::OnTarget)
				{
					Color = SuccessColor;
				}
			}

			return SNew(SBox)
				.MinDesiredHeight(32.0f)
				.Padding(8.0f, 4.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Text))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					.ColorAndOpacity(FSlateColor(Color))
					.ToolTipText(FText::FromString(Text))
				];
		}

	private:
		TSharedPtr<FReviewRow> Row;
		FName LevelName;
	};
}

void SCurveToolWindow::Construct(const FArguments& InArgs)
{
	TuningAsset = TStrongObjectPtr<UDungeonTuningAsset>(UDungeonTuningAsset::CreateSample(ActivePreset));

	ChildSlot
	[
		SNew(SSplitter)

		+ SSplitter::Slot()
		.Value(0.32f)
		[
			MakeSettingsPanel()
		]

		+ SSplitter::Slot()
		.Value(0.68f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(12.0f, 10.0f, 12.0f, 6.0f)
			[
				MakeButtonRow()
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(12.0f, 6.0f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.035f, 0.042f, 0.055f))
				.Padding(14.0f, 10.0f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SHorizontalBox)

						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(0.0f, 0.0f, 10.0f, 0.0f)
						[
							SNew(SCircularThrobber)
							.Radius(9.0f)
							.NumPieces(6)
							.ColorAndOpacity(FSlateColor(SuccessColor))
							.Visibility_Lambda([this]() { return CanEditTuning() ? EVisibility::Collapsed : EVisibility::Visible; })
						]

						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						.VAlign(VAlign_Center)
						[
							SAssignNew(FeedbackTitleText, STextBlock)
							.Text(LOCTEXT("Ready", "Ready to simulate"))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
							.ColorAndOpacity(FSlateColor(NeutralColor))
						]
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 4.0f, 0.0f, 0.0f)
					[
						SAssignNew(FeedbackDetailText, STextBlock)
						.Text(LOCTEXT("ReadyDetail", "Run the current tuning or search for a suggestion."))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(FSlateColor(MutedColor))
						.AutoWrapText(true)
					]
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(12.0f, 6.0f)
			[
				SAssignNew(Chart, SCurveChart)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(12.0f, 6.0f)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
				.Padding(14.0f, 10.0f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 0.0f, 0.0f, 8.0f)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ResultsHeading", "Results and tuning changes"))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SBox)
						.MaxDesiredHeight(210.0f)
						[
							SNew(SScrollBox)

							+ SScrollBox::Slot()
							[
								SAssignNew(ResultsText, STextBlock)
								.Text(LOCTEXT("NoResults", "No simulation results yet."))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
								.LineHeightPercentage(1.35f)
								.AutoWrapText(true)
							]
						]
					]
				]
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			.Padding(12.0f, 6.0f, 12.0f, 12.0f)
			[
				MakeReviewList()
			]
		]
	];

	if (GEditor)
	{
		GEditor->RegisterForUndo(this);
	}
}

SCurveToolWindow::~SCurveToolWindow()
{
	// Let outstanding pure-data work finish
	if (SearchFuture.IsValid())
	{
		SearchFuture.Wait();
	}
}

TSharedRef<SWidget> SCurveToolWindow::MakeSettingsPanel()
{
	FDetailsViewArgs DetailsViewArgs;
	DetailsViewArgs.bHideSelectionTip = true;
	DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;

	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	SettingsDetails = PropertyModule.CreateDetailView(DetailsViewArgs);
	SettingsDetails->SetObject(TuningAsset.Get());
	SettingsDetails->OnFinishedChangingProperties().AddSP(this, &SCurveToolWindow::OnSettingsChanged);

	return SNew(SVerticalBox)
		.IsEnabled(this, &SCurveToolWindow::CanEditTuning)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f, 12.0f, 8.0f, 8.0f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("SettingsHeading", "Dungeon settings"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f, 2.0f, 12.0f, 8.0f)
		[
			SNew(SComboButton)
			.OnGetMenuContent(this, &SCurveToolWindow::MakeSampleMenu)
			.ButtonContent()
			[
				SNew(STextBlock).Text(this, &SCurveToolWindow::GetSampleName)
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f, 0.0f, 12.0f, 4.0f)
		[
			SNew(STextBlock).Text(LOCTEXT("AssetLabel", "Or choose a saved tuning asset"))
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(12.0f, 0.0f, 12.0f, 8.0f)
		[
			SNew(SObjectPropertyEntryBox)
			.AllowedClass(UDungeonTuningAsset::StaticClass())
			.ObjectPath(this, &SCurveToolWindow::GetAssetPath)
			.OnObjectChanged(this, &SCurveToolWindow::SelectAsset)
			.AllowClear(true)
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			SettingsDetails.ToSharedRef()
		];
}

TSharedRef<SWidget> SCurveToolWindow::MakeSampleMenu()
{
	FMenuBuilder Menu(true, nullptr);
	for (const FName Preset : { FName(TEXT("Expanded")), FName(TEXT("Benchmark")), FName(TEXT("Draft")) })
	{
		const FText Label = FText::FromName(Preset);
		Menu.AddMenuEntry(Label, LOCTEXT("SampleTip", "Open a fresh temporary copy of this sample."), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SCurveToolWindow::SelectSample, Preset)));
	}
	return Menu.MakeWidget();
}

void SCurveToolWindow::SelectSample(FName Preset)
{
	if (!CanEditTuning()) return;
	SetTuningAsset(UDungeonTuningAsset::CreateSample(Preset), Preset);
}

void SCurveToolWindow::SelectAsset(const FAssetData& AssetData)
{
	if (!CanEditTuning()) return;
	if (UDungeonTuningAsset* Asset = Cast<UDungeonTuningAsset>(AssetData.GetAsset()))
	{
		SetTuningAsset(Asset, NAME_None);
	}
	else
	{
		SelectSample(TEXT("Expanded"));
	}
}

void SCurveToolWindow::SetTuningAsset(UDungeonTuningAsset* Asset, FName Preset)
{
	TuningAsset.Reset(Asset);
	ActivePreset = Preset;
	SelectedPlayerTypeIndex = 0;
	SettingsDetails->SetObject(TuningAsset.Get());
	ClearSuggestion();
	ShowCurrentResults(LOCTEXT("DatasetSelected", "Dataset loaded"));
}

FText SCurveToolWindow::GetSampleName() const
{
	if (ActivePreset.IsNone())
	{
		return LOCTEXT("CustomDataset", "Custom asset (choose a sample)");
	}
	return FText::FromString(FString::Printf(TEXT("%s sample (temporary)"), *ActivePreset.ToString()));
}

FString SCurveToolWindow::GetAssetPath() const
{
	return ActivePreset.IsNone() ? TuningAsset->GetPathName() : FString();
}

TSharedRef<SWidget> SCurveToolWindow::MakeButtonRow()
{
	const FSlateFontInfo ButtonFont = FCoreStyle::GetDefaultFontStyle("Bold", 12);

	return SNew(SHorizontalBox)

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.0f, 0.0f, 8.0f, 0.0f)
		[
			SNew(STextBlock).Text(LOCTEXT("PlayerType", "Player type")).Font(ButtonFont)
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(0.0f, 0.0f, 16.0f, 0.0f)
		[
			SNew(SComboButton)
			.IsEnabled(this, &SCurveToolWindow::CanEditTuning)
			.OnGetMenuContent(this, &SCurveToolWindow::MakePlayerMenu)
			.ToolTipText(LOCTEXT("PlayerTypeTip", "Simulate and optimize for the selected player type."))
			.ButtonContent()
			[
				SNew(STextBlock).Text(this, &SCurveToolWindow::GetSelectedPlayerName).Font(ButtonFont)
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			SNew(SButton)
			.ContentPadding(FMargin(14.0f, 8.0f))
			.IsEnabled(this, &SCurveToolWindow::CanEditTuning)
			.OnClicked(this, &SCurveToolWindow::OnRunClicked)
			.ToolTipText(LOCTEXT("RunTip", "Simulate the current settings and clear any pending suggestion."))
			[
				SNew(STextBlock).Text(LOCTEXT("Run", "Run simulation")).Font(ButtonFont)
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(0.0f, 0.0f, 10.0f, 0.0f)
		[
			SNew(SButton)
			.ContentPadding(FMargin(14.0f, 8.0f))
			.IsEnabled(this, &SCurveToolWindow::CanEditTuning)
			.OnClicked(this, &SCurveToolWindow::OnSuggestClicked)
			.ToolTipText(LOCTEXT("SuggestTip", "Search within the knob limits without changing the asset."))
			[
				SNew(STextBlock).Text(LOCTEXT("Suggest", "Move toward curve")).Font(ButtonFont)
			]
		]

		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "PrimaryButton")
			.ContentPadding(FMargin(14.0f, 8.0f))
			.IsEnabled(this, &SCurveToolWindow::HasSuggestion)
			.OnClicked(this, &SCurveToolWindow::OnAcceptClicked)
			.ToolTipText(LOCTEXT("AcceptTip", "Apply the current suggestion. Use Ctrl+Z to undo."))
			[
				SNew(STextBlock).Text(LOCTEXT("Accept", "Accept changes")).Font(ButtonFont)
			]
		];
}

TSharedRef<SWidget> SCurveToolWindow::MakePlayerMenu()
{
	FMenuBuilder Menu(true, nullptr);
	for (int32 Index = 0; Index < TuningAsset->Tuning.PlayerTypes.Num(); ++Index)
	{
		const FDungeonPlayerType& Type = TuningAsset->Tuning.PlayerTypes[Index];
		Menu.AddMenuEntry(FText::FromName(Type.Name), FText::GetEmpty(), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SCurveToolWindow::SelectPlayerType, Index)));
	}
	return Menu.MakeWidget();
}

FText SCurveToolWindow::GetSelectedPlayerName() const
{
	const TArray<FDungeonPlayerType>& Types = TuningAsset->Tuning.PlayerTypes;
	return Types.IsValidIndex(SelectedPlayerTypeIndex) ? FText::FromName(Types[SelectedPlayerTypeIndex].Name) :
		LOCTEXT("MissingType", "None configured");
}

void SCurveToolWindow::RefreshPlayerSelection()
{
	if (!TuningAsset->Tuning.PlayerTypes.IsValidIndex(SelectedPlayerTypeIndex))
	{
		SelectedPlayerTypeIndex = 0;
	}
}

void SCurveToolWindow::SelectPlayerType(int32 Index)
{
	if (!CanEditTuning() || !TuningAsset->Tuning.PlayerTypes.IsValidIndex(Index)) return;
	if (SelectedPlayerTypeIndex == Index) return;

	SelectedPlayerTypeIndex = Index;
	ShowCurrentResults(LOCTEXT("PlayerSelected", "Player type changed"));
}

bool SCurveToolWindow::CheckInputs(bool bSearching)
{
	FString Error = TuningAsset->Tuning.GetValidationError();
	if (Error.IsEmpty() && (TuningAsset->PlayersPerTry <= 0 || (bSearching && TuningAsset->MaxTries <= 0)))
	{
		Error = TEXT("Players per try and search tries must be positive.");
	}
	if (Error.IsEmpty() && bSearching)
	{
		Error = TuningKnobs::GetValidationError(TuningAsset->Tuning, TuningAsset->Knobs);
	}
	if (Error.IsEmpty()) return true;

	ClearSuggestion();
	UpdateChart({}, {});
	ResultsText->SetText(LOCTEXT("InvalidReport", "Correct the dungeon settings and try again."));
	SetFeedback(LOCTEXT("InvalidTuning", "Check dungeon settings"), FText::FromString(Error), WarningColor);
	return false;
}

void SCurveToolWindow::SetFeedback(const FText& Title, const FText& Detail, const FLinearColor& Color)
{
	FeedbackTitleText->SetText(Title);
	FeedbackTitleText->SetColorAndOpacity(FSlateColor(Color));
	FeedbackDetailText->SetText(Detail);
}

void SCurveToolWindow::ClearSuggestion()
{
	SuggestedTuning.Reset();
	ReviewRows.Reset();
	ReviewList->RequestListRefresh();
}

void SCurveToolWindow::ShowCurrentResults(const FText& Heading)
{
	RefreshPlayerSelection();
	if (!CheckInputs(false)) return;

	const TArray<FLevelSummary> Summaries = SimulateAndSummarize(TuningAsset->Tuning);
	const float Distance = DungeonSimulator::GetDistanceFromCurve(Summaries);
	const FString Report = FString::Join(DungeonSimulator::DescribeSummaries(Summaries), TEXT("\n"));

	ClearSuggestion();
	ShowCurrentReview(Summaries);
	UpdateChart(Summaries, {});
	ResultsText->SetText(FText::FromString(Report));
	SetFeedback(Heading, FText::FromString(FString::Printf(
		TEXT("%s   |   %d simulated players   |   Curve distance: %.3f"), *GetSelectedPlayerName().ToString(), TuningAsset->PlayersPerTry, Distance)), NeutralColor);
}

bool SCurveToolWindow::CanEditTuning() const
{
	return !SearchFuture.IsValid();
}

FReply SCurveToolWindow::OnRunClicked()
{
	if (CanEditTuning())
	{
		ShowCurrentResults(LOCTEXT("RunComplete", "Simulation complete"));
	}

	return FReply::Handled();
}

FReply SCurveToolWindow::OnSuggestClicked()
{
	if (!CanEditTuning())
	{
		return FReply::Handled();
	}

	RefreshPlayerSelection();
	if (!CheckInputs(true)) return FReply::Handled();

	ClearSuggestion();
	UpdateChart({}, {});
	ResultsText->SetText(LOCTEXT("SearchingReport", "Evaluating tuning candidates..."));
	SearchInputs.Tuning = TuningAsset->Tuning;
	SearchInputs.Knobs = TuningAsset->Knobs;
	SearchInputs.PlayersPerTry = TuningAsset->PlayersPerTry;
	SearchInputs.MaxTries = TuningAsset->MaxTries;
	SearchInputs.PlayerTypeIndex = SelectedPlayerTypeIndex;
	SearchStartedAt = FPlatformTime::Seconds();
	bSearchInvalidated = false;

	// Only copies cross to the worker thread
	SearchFuture = Async(EAsyncExecution::ThreadPool, [Inputs = SearchInputs]()
	{
		FSearchWorkResult WorkResult;
		WorkResult.SearchResult = CurveSearch::SearchTowardCurve(
			Inputs.Tuning, Inputs.Knobs, Inputs.PlayersPerTry, Inputs.MaxTries, Inputs.PlayerTypeIndex);
		WorkResult.Changes = CurveSearch::DescribeChanges(
			Inputs.Tuning, WorkResult.SearchResult.BestTuning, Inputs.Knobs);

		const TArray<FPlayerLevelResult> BeforePlayers = DungeonSimulator::SimulateManyPlayers(
			Inputs.Tuning, Inputs.Tuning.PlayerTypes[Inputs.PlayerTypeIndex], Inputs.PlayersPerTry);
		WorkResult.BeforeSummaries = DungeonSimulator::SummarizeLevels(Inputs.Tuning, BeforePlayers);

		const FDungeonTuning& BestTuning = WorkResult.SearchResult.BestTuning;
		const TArray<FPlayerLevelResult> AfterPlayers = DungeonSimulator::SimulateManyPlayers(
			BestTuning, BestTuning.PlayerTypes[Inputs.PlayerTypeIndex], Inputs.PlayersPerTry);
		WorkResult.AfterSummaries = DungeonSimulator::SummarizeLevels(BestTuning, AfterPlayers);

		return WorkResult;
	});

	UpdateSearchFeedback();
	RegisterActiveTimer(0.1f, FWidgetActiveTimerDelegate::CreateSP(this, &SCurveToolWindow::PollSearch));

	return FReply::Handled();
}

void SCurveToolWindow::UpdateSearchFeedback()
{
	const double Elapsed = FPlatformTime::Seconds() - SearchStartedAt;
	const FText Heading = bSearchInvalidated ? LOCTEXT("SearchInvalidated", "Finishing outdated search") :
		LOCTEXT("Searching", "Searching for a better curve");
	const FString Detail = FString::Printf(TEXT("%.1f seconds elapsed   |   %d players per try   |   Up to %d tries"),
		Elapsed, SearchInputs.PlayersPerTry, SearchInputs.MaxTries);

	SetFeedback(Heading, FText::FromString(Detail), NeutralColor);
}

bool SCurveToolWindow::SearchInputsStillMatch() const
{
	if (bSearchInvalidated || SelectedPlayerTypeIndex != SearchInputs.PlayerTypeIndex || TuningAsset->PlayersPerTry != SearchInputs.PlayersPerTry ||
		TuningAsset->MaxTries != SearchInputs.MaxTries || TuningAsset->Knobs.Num() != SearchInputs.Knobs.Num())
	{
		return false;
	}

	if (!FDungeonTuning::StaticStruct()->CompareScriptStruct(&TuningAsset->Tuning, &SearchInputs.Tuning, 0))
	{
		return false;
	}

	for (int32 Index = 0; Index < SearchInputs.Knobs.Num(); ++Index)
	{
		if (!FTuningKnob::StaticStruct()->CompareScriptStruct(&TuningAsset->Knobs[Index], &SearchInputs.Knobs[Index], 0))
		{
			return false;
		}
	}

	return true;
}

EActiveTimerReturnType SCurveToolWindow::PollSearch(double InCurrentTime, float InDeltaTime)
{
	if (!SearchFuture.IsValid())
	{
		return EActiveTimerReturnType::Stop;
	}

	if (!SearchFuture.IsReady())
	{
		UpdateSearchFeedback();
		return EActiveTimerReturnType::Continue;
	}

	// Only Slate's thread updates widgets
	const FSearchWorkResult WorkResult = SearchFuture.Consume();

	if (SearchInputsStillMatch())
	{
		ShowSearchResult(WorkResult);
	}
	else
	{
		ResultsText->SetText(LOCTEXT("SearchDiscardedReport", "The settings changed during the search."));
		SetFeedback(LOCTEXT("SearchDiscarded", "Search result discarded"),
			LOCTEXT("SearchDiscardedDetail", "Generate a fresh suggestion using the current settings."), WarningColor);
	}

	return EActiveTimerReturnType::Stop;
}

void SCurveToolWindow::ShowSearchResult(const FSearchWorkResult& WorkResult)
{
	const FCurveSearchResult& SearchResult = WorkResult.SearchResult;
	const TArray<FString>& Changes = WorkResult.Changes;
	const TArray<FLevelSummary>& BeforeSummaries = WorkResult.BeforeSummaries;
	const TArray<FLevelSummary>& AfterSummaries = WorkResult.AfterSummaries;

	if (Changes.IsEmpty())
	{
		ShowCurrentReview(BeforeSummaries);
		UpdateChart(BeforeSummaries, {});
		ResultsText->SetText(FText::FromString(FString::Join(
			DungeonSimulator::DescribeSummaries(BeforeSummaries), TEXT("\n"))));
		SetFeedback(LOCTEXT("NoImprovement", "No better tuning found"),
			FText::FromString(FString::Printf(TEXT("%d tries in %.1f seconds   |   Distance: %.3f"),
			SearchResult.Tries, SearchResult.Seconds, SearchResult.StartDistance)), NeutralColor);
		return;
	}

	SuggestedTuning = SearchResult.BestTuning;

	UpdateChart(BeforeSummaries, AfterSummaries);

	int32 SideEffects = 0;
	int32 HigherQuitRates = 0;
	for (const FReviewRow& Row : SuggestionReview::BuildRows(BeforeSummaries, AfterSummaries))
	{
		ReviewRows.Add(MakeShared<FReviewRow>(Row));
		SideEffects += Row.bIsSideEffect ? 1 : 0;
		HigherQuitRates += Row.bQuitRateIncreased ? 1 : 0;
	}

	ReviewList->RequestListRefresh();
	ResultsText->SetText(FText::FromString(FString::Join(Changes, TEXT("\n"))));

	const FString Heading = FString::Printf(TEXT("Suggestion ready   |   %.3f to %.3f"),
		SearchResult.StartDistance, SearchResult.BestDistance);
	const FString Detail = FString::Printf(TEXT("%s   |   %d changes   |   %d tries in %.1f seconds   |   %d curve side effects   |   Higher quit rate: %d level(s)"),
		*GetSelectedPlayerName().ToString(), Changes.Num(), SearchResult.Tries, SearchResult.Seconds, SideEffects, HigherQuitRates);
	const bool bNeedsReview = SideEffects > 0 || HigherQuitRates > 0;
	SetFeedback(FText::FromString(Heading), FText::FromString(Detail), bNeedsReview ? WarningColor : SuccessColor);
}

void SCurveToolWindow::UpdateChart(const TArray<FLevelSummary>& Before, const TArray<FLevelSummary>& After)
{
	TArray<float> Target;
	TArray<float> BeforeCurve;
	TArray<float> AfterCurve;
	TArray<float> UnluckyCurve;

	for (const FLevelSummary& LevelSummary : Before)
	{
		Target.Add(LevelSummary.TargetChallenge);
		if (LevelSummary.PlayersWhoArrived > 0)
		{
			BeforeCurve.Add(LevelSummary.AverageChallenge);
		}
	}

	for (const FLevelSummary& LevelSummary : After)
	{
		if (LevelSummary.PlayersWhoArrived > 0)
		{
			AfterCurve.Add(LevelSummary.AverageChallenge);
		}
	}

	const TArray<FLevelSummary>& VisibleSummaries = After.IsEmpty() ? Before : After;
	for (const FLevelSummary& Summary : VisibleSummaries)
	{
		if (Summary.PlayersWhoArrived == 0)
		{
			break;
		}
		UnluckyCurve.Add(Summary.UnluckyChallenge);
	}

	Chart->SetCurves(Target, BeforeCurve, AfterCurve, UnluckyCurve);
}

void SCurveToolWindow::ShowCurrentReview(const TArray<FLevelSummary>& Summaries)
{
	ReviewRows.Reset();
	for (FReviewRow& Row : SuggestionReview::BuildRows(Summaries, Summaries))
	{
		Row.bIsComparison = false;
		ReviewRows.Add(MakeShared<FReviewRow>(Row));
	}
	ReviewList->RequestListRefresh();
}

TSharedRef<SWidget> SCurveToolWindow::MakeReviewList()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(12.0f, 10.0f)
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 8.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("ReviewHeading", "Per-level results"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(LOCTEXT("EmptyReview", "Run a simulation or generate a suggestion to compare outcomes."))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				.ColorAndOpacity(FSlateColor(MutedColor))
				.AutoWrapText(true)
				.Visibility_Lambda([this]() { return ReviewRows.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SAssignNew(ReviewList, SListView<TSharedPtr<FReviewRow>>)
				.ListItemsSource(&ReviewRows)
				.SelectionMode(ESelectionMode::None)
				.OnGenerateRow(this, &SCurveToolWindow::MakeReviewRow)
				.Visibility_Lambda([this]() { return ReviewRows.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
				.HeaderRow
				(
					SNew(SHeaderRow)

					+ SHeaderRow::Column("Level").DefaultLabel(LOCTEXT("LevelColumn", "Level")).FixedWidth(168.0f)
					+ SHeaderRow::Column("Target").DefaultLabel(LOCTEXT("TargetColumn", "Target")).FixedWidth(70.0f)
					+ SHeaderRow::Column("Before").DefaultLabel(LOCTEXT("BeforeColumn", "Current / Before")).FixedWidth(120.0f)
					+ SHeaderRow::Column("After").DefaultLabel(LOCTEXT("AfterColumn", "Proposed")).FixedWidth(108.0f)
					+ SHeaderRow::Column("Change").DefaultLabel(LOCTEXT("ChangeColumn", "Change")).FixedWidth(72.0f)
					+ SHeaderRow::Column("Arrivals").DefaultLabel(LOCTEXT("ArrivalsColumn", "Arrivals")).FixedWidth(124.0f)
					+ SHeaderRow::Column("P90").DefaultLabel(LOCTEXT("P90Column", "P90 challenge")).FixedWidth(118.0f)
					+ SHeaderRow::Column("Quit").DefaultLabel(LOCTEXT("QuitColumn", "Quit rate")).FixedWidth(124.0f)
					+ SHeaderRow::Column("Result").DefaultLabel(LOCTEXT("ResultColumn", "Outcome")).FillWidth(1.0f)
				)
			]
		];
}

TSharedRef<ITableRow> SCurveToolWindow::MakeReviewRow(TSharedPtr<FReviewRow> Row, const TSharedRef<STableViewBase>& OwnerTable)
{
	const TArray<FDungeonLevel>& Levels = TuningAsset->Tuning.Levels;
	const FName Name = Levels.IsValidIndex(Row->LevelIndex) ? Levels[Row->LevelIndex].Name : NAME_None;
	return SNew(SCurveReviewRow, OwnerTable).Row(Row).LevelName(Name);
}

FReply SCurveToolWindow::OnAcceptClicked()
{
	if (!HasSuggestion() || !CheckInputs(true))
	{
		return FReply::Handled();
	}

	const TArray<FString> Changes = CurveSearch::DescribeChanges(
		TuningAsset->Tuning, SuggestedTuning.GetValue(), TuningAsset->Knobs);
	const TArray<FLevelSummary> BeforeSummaries = SimulateAndSummarize(TuningAsset->Tuning);
	const float BeforeDistance = DungeonSimulator::GetDistanceFromCurve(BeforeSummaries);

	{
		const FScopedTransaction Transaction(LOCTEXT("AcceptSuggestion", "Accept Curve Suggestion"));
		TuningAsset->Modify();
		TuningAsset->Tuning = SuggestedTuning.GetValue();
	}

	const TArray<FLevelSummary> Summaries = SimulateAndSummarize(TuningAsset->Tuning);
	const float AfterDistance = DungeonSimulator::GetDistanceFromCurve(Summaries);

	ClearSuggestion();
	ShowCurrentReview(Summaries);
	UpdateChart(Summaries, {});

	TArray<FString> Lines = Changes;
	Lines.Add(TEXT(""));
	Lines.Add(TEXT("Current simulation"));
	Lines.Append(DungeonSimulator::DescribeSummaries(Summaries));
	ResultsText->SetText(FText::FromString(FString::Join(Lines, TEXT("\n"))));

	SetFeedback(LOCTEXT("Accepted", "Changes applied"),
		FText::FromString(FString::Printf(TEXT("%d values updated   |   Distance %.3f to %.3f   |   Ctrl+Z to undo. %s"),
			Changes.Num(), BeforeDistance, AfterDistance,
			TuningAsset->GetOutermost() == GetTransientPackage() ? TEXT("Sample changes are temporary.") : TEXT("Save the asset to keep these changes."))), SuccessColor);

	return FReply::Handled();
}

bool SCurveToolWindow::HasSuggestion() const
{
	return CanEditTuning() && SuggestedTuning.IsSet() && SearchInputsStillMatch();
}

void SCurveToolWindow::OnSettingsChanged(const FPropertyChangedEvent& Event)
{
	if (!CanEditTuning())
	{
		bSearchInvalidated = true;
		return;
	}

	RefreshPlayerSelection();
	ClearSuggestion();
	UpdateChart({}, {});
	if (!CheckInputs(false)) return;
	ResultsText->SetText(LOCTEXT("SettingsChangedReport", "Previous results are outdated."));
	SetFeedback(LOCTEXT("SettingsChanged", "Settings changed"),
		LOCTEXT("SettingsChangedDetail", "Run or generate a fresh suggestion to see the new curve."), NeutralColor);
}

bool SCurveToolWindow::MatchesContext(const FTransactionContext& Context,
	const TArray<TPair<UObject*, FTransactionObjectEvent>>& Objects) const
{
	for (const TPair<UObject*, FTransactionObjectEvent>& Object : Objects)
	{
		if (Object.Key == TuningAsset.Get())
		{
			return true;
		}
	}

	return false;
}

void SCurveToolWindow::PostUndo(bool bSuccess)
{
	if (!bSuccess)
	{
		return;
	}

	if (!CanEditTuning())
	{
		bSearchInvalidated = true;
		return;
	}

	ShowCurrentResults(LOCTEXT("UndoComplete", "Undo complete"));
}

void SCurveToolWindow::PostRedo(bool bSuccess)
{
	if (!bSuccess)
	{
		return;
	}

	if (!CanEditTuning())
	{
		bSearchInvalidated = true;
		return;
	}

	ShowCurrentResults(LOCTEXT("RedoComplete", "Redo complete"));
}

TArray<FLevelSummary> SCurveToolWindow::SimulateAndSummarize(const FDungeonTuning& Tuning) const
{
	const TArray<FPlayerLevelResult> Results = DungeonSimulator::SimulateManyPlayers(Tuning, Tuning.PlayerTypes[SelectedPlayerTypeIndex], TuningAsset->PlayersPerTry);

	return DungeonSimulator::SummarizeLevels(Tuning, Results);
}

#undef LOCTEXT_NAMESPACE
