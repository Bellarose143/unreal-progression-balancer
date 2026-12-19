#include "SCurveChart.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateLayoutTransform.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor PanelColor(0.035f, 0.042f, 0.055f);
	const FLinearColor PlotColor(0.025f, 0.031f, 0.041f);
	const FLinearColor GridColor(0.075f, 0.090f, 0.11f);
	const FLinearColor AxisColor(0.24f, 0.28f, 0.32f);
	const FLinearColor LabelColor(0.52f, 0.58f, 0.66f);
	const FLinearColor TargetColor(0.82f, 0.86f, 0.92f);
	const FLinearColor BeforeColor(0.97f, 0.53f, 0.22f);
	const FLinearColor AfterColor(0.20f, 0.79f, 0.66f);
	const FLinearColor UnluckyColor(0.79f, 0.63f, 1.0f);

	void DrawLabel(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry,
		const FVector2f Position, const FVector2f Size, const FString& Text,
		const FLinearColor& Color, const FSlateFontInfo& Font)
	{
		const FPaintGeometry TextGeometry = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position));
		FSlateDrawElement::MakeText(OutDrawElements, LayerId, TextGeometry, Text, Font, ESlateDrawEffect::None, Color);
	}

	void DrawBox(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry,
		const FVector2f Position, const FVector2f Size, const FLinearColor& Color)
	{
		const FSlateBrush* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
		const FPaintGeometry BoxGeometry = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, BoxGeometry, Brush, ESlateDrawEffect::None, Color);
	}

	void DrawLine(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry,
		const FVector2f Start, const FVector2f End, const FLinearColor& Color, float Thickness = 1.0f)
	{
		const TArray<FVector2f> Points = { Start, End };
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), Points,
			ESlateDrawEffect::None, Color, true, Thickness);
	}

	float GetHighestChallenge(const TArray<float>& Values)
	{
		float HighestValue = 0.0f;

		for (const float Value : Values)
		{
			if (FMath::IsFinite(Value))
			{
				HighestValue = FMath::Max(HighestValue, Value);
			}
		}

		return HighestValue;
	}

	void DrawLegendItem(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry,
		float X, const FString& Label, const FLinearColor& Color, const FSlateFontInfo& Font, bool bDashed, float Y = 47.0f)
	{
		const FVector2f Start(X, Y);
		const FVector2f End(X + 18.0f, Y);

		if (bDashed)
		{
			FSlateDrawElement::MakeDashedLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(),
				TArray<FVector2f>{Start, End}, ESlateDrawEffect::None, Color, 2.0f, 4.0f);
		}
		else
		{
			DrawLine(OutDrawElements, LayerId, Geometry, Start, End, Color, 2.0f);
		}

		DrawLabel(OutDrawElements, LayerId, Geometry, FVector2f(X + 24.0f, Y - 7.0f),
			FVector2f(250.0f, 16.0f), Label, Color, Font);
	}
}

void SCurveChart::Construct(const FArguments& InArgs)
{
	SetClipping(EWidgetClipping::ClipToBounds);
}

void SCurveChart::SetCurves(const TArray<float>& InTarget, const TArray<float>& InBefore, const TArray<float>& InAfter, const TArray<float>& InUnlucky)
{
	Target = InTarget;
	Before = InBefore;
	After = InAfter;
	Unlucky = InUnlucky;

	// Asks Slate to draw this widget again
	Invalidate(EInvalidateWidgetReason::Paint);
}

FVector2D SCurveChart::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(480.0, 360.0);
}

FVector2f SCurveChart::GetPointOnChart(int32 LevelIndex, int32 LevelCount, float Value, float HighestValue, FVector2f ChartSize)
{
	const float Gaps = FMath::Max(1, LevelCount - 1);
	const float XAxis = LevelIndex / Gaps * ChartSize.X;
	const float Height = Value / HighestValue * ChartSize.Y;
	const float YAxis = ChartSize.Y - Height;
	return FVector2f(XAxis, YAxis);
}

void SCurveChart::DrawCurve(const TArray<float>& Values, const FLinearColor& Color, const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, FVector2f PlotOrigin, FVector2f PlotSize,
	int32 LevelCount, float HighestValue, bool bDashed) const
{
	if (Values.IsEmpty())
	{
		return;
	}

	TArray<FVector2f> Points;
	Points.Reserve(Values.Num());

	for (int32 Index = 0; Index < Values.Num(); ++Index)
	{
		const FVector2f Point = GetPointOnChart(Index, LevelCount, Values[Index], HighestValue, PlotSize);
		Points.Add(PlotOrigin + Point);
	}

	if (Points.Num() >= 2)
	{
		if (bDashed)
		{
			TArray<FVector2f> DashedPoints = Points;
			FSlateDrawElement::MakeDashedLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(),
				MoveTemp(DashedPoints), ESlateDrawEffect::None, Color, 1.8f, 6.0f);
		}
		else
		{
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Points,
				ESlateDrawEffect::None, Color, true, 2.5f);
		}
	}

	// Mark the sampled levels
	for (const FVector2f& Point : Points)
	{
		if (bDashed)
		{
			const TArray<FVector2f> Marker = {
				Point + FVector2f(0.0f, -4.0f), Point + FVector2f(4.0f, 0.0f),
				Point + FVector2f(0.0f, 4.0f), Point + FVector2f(-4.0f, 0.0f),
				Point + FVector2f(0.0f, -4.0f)
			};
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(),
				Marker, ESlateDrawEffect::None, Color, true, 1.5f);
		}
		else
		{
			DrawBox(OutDrawElements, LayerId + 1, AllottedGeometry, Point - FVector2f(3.5f, 3.5f),
				FVector2f(7.0f, 7.0f), Color);
		}
	}
}

int32 SCurveChart::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f PanelSize = AllottedGeometry.GetLocalSize();
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);

	DrawBox(OutDrawElements, LayerId, AllottedGeometry, FVector2f::ZeroVector, PanelSize, PanelColor);
	DrawLabel(OutDrawElements, LayerId + 1, AllottedGeometry, FVector2f(14.0f, 9.0f),
		FVector2f(FMath::Max(0.0f, PanelSize.X - 28.0f), 23.0f), TEXT("Challenge by level"), TargetColor, TitleFont);

	if (PanelSize.X < 260.0f || PanelSize.Y < 160.0f)
	{
		DrawLabel(OutDrawElements, LayerId + 1, AllottedGeometry, FVector2f(14.0f, 48.0f),
			FVector2f(220.0f, 20.0f), TEXT("Widen the panel to view the chart."), LabelColor, LabelFont);
		return LayerId + 1;
	}

	const int32 LevelCount = FMath::Max3(Target.Num(), Before.Num(), After.Num());

	if (LevelCount == 0)
	{
		DrawLabel(OutDrawElements, LayerId + 1, AllottedGeometry, FVector2f(14.0f, 48.0f),
			FVector2f(PanelSize.X - 28.0f, 20.0f), TEXT("The progression curve appears after a run or search."), LabelColor, LabelFont);
		return LayerId + 1;
	}

	// Label the visible curves
	const float LegendWidth = FMath::Min(120.0f, (PanelSize.X - 28.0f) / 3.0f);
	DrawLegendItem(OutDrawElements, LayerId + 2, AllottedGeometry, 14.0f, TEXT("Target"), TargetColor, LabelFont, true);
	DrawLegendItem(OutDrawElements, LayerId + 2, AllottedGeometry, 14.0f + LegendWidth, After.IsEmpty() ? TEXT("Current") : TEXT("Before"), BeforeColor, LabelFont, false);

	if (!After.IsEmpty())
	{
		DrawLegendItem(OutDrawElements, LayerId + 2, AllottedGeometry, 14.0f + 2.0f * LegendWidth,
			TEXT("Proposed"), AfterColor, LabelFont, false);
	}

	if (!Unlucky.IsEmpty())
	{
		DrawLegendItem(OutDrawElements, LayerId + 2, AllottedGeometry, 14.0f,
			After.IsEmpty() ? TEXT("Current P90 (~10% have it harder)") : TEXT("Proposed P90 (~10% have it harder)"),
			UnluckyColor, LabelFont, true, 66.0f);
	}

	// Keep the scale anchored at zero
	const float LargestValue = FMath::Max3(GetHighestChallenge(Target), GetHighestChallenge(Before), GetHighestChallenge(After));
	const float DesiredMaximum = FMath::Max3(1.5f, LargestValue, GetHighestChallenge(Unlucky));
	float TickStep = 0.25f;

	while (DesiredMaximum / TickStep > 6.0f)
	{
		TickStep *= 2.0f;
	}

	const int32 TickCount = FMath::Min(6, FMath::CeilToInt(DesiredMaximum / TickStep));
	const float HighestValue = TickCount * TickStep;
	const FVector2f PlotOrigin(58.0f, 92.0f);
	const FVector2f PlotSize(PanelSize.X - PlotOrigin.X - 26.0f, PanelSize.Y - PlotOrigin.Y - 43.0f);

	DrawBox(OutDrawElements, LayerId + 1, AllottedGeometry, PlotOrigin, PlotSize, PlotColor);

	// Horizontal grid and challenge values
	for (int32 Tick = 0; Tick <= TickCount; ++Tick)
	{
		const float Value = Tick * TickStep;
		const FVector2f Point = GetPointOnChart(0, LevelCount, Value, HighestValue, PlotSize) + PlotOrigin;
		const bool bHealthBudget = FMath::IsNearlyEqual(Value, 1.0f);
		const FLinearColor LineColor = bHealthBudget ? AxisColor : GridColor;
		DrawLine(OutDrawElements, LayerId + 2, AllottedGeometry, Point,
			Point + FVector2f(PlotSize.X, 0.0f), LineColor);

		const FString ValueLabel = FString::Printf(TEXT("%.2f"), Value);
		DrawLabel(OutDrawElements, LayerId + 2, AllottedGeometry, FVector2f(12.0f, Point.Y - 7.0f),
			FVector2f(40.0f, 16.0f), ValueLabel, bHealthBudget ? TargetColor : LabelColor, LabelFont);
	}

	// Vertical grid and level numbers
	const int32 MaxLabels = FMath::Max(1, FMath::FloorToInt(PlotSize.X / 48.0f));
	const int32 LabelStep = FMath::Max(1, FMath::DivideAndRoundUp(LevelCount, MaxLabels));

	for (int32 Index = 0; Index < LevelCount; Index += LabelStep)
	{
		const FVector2f Point = GetPointOnChart(Index, LevelCount, 0.0f, HighestValue, PlotSize) + PlotOrigin;
		DrawLine(OutDrawElements, LayerId + 2, AllottedGeometry,
			FVector2f(Point.X, PlotOrigin.Y), Point, GridColor);
		DrawLabel(OutDrawElements, LayerId + 2, AllottedGeometry,
			FVector2f(Point.X - 9.0f, Point.Y + 7.0f), FVector2f(30.0f, 16.0f),
			FString::Printf(TEXT("L%d"), Index + 1), LabelColor, LabelFont);
	}

	DrawLine(OutDrawElements, LayerId + 2, AllottedGeometry, PlotOrigin,
		PlotOrigin + FVector2f(0.0f, PlotSize.Y), AxisColor);
	DrawLine(OutDrawElements, LayerId + 2, AllottedGeometry, PlotOrigin + FVector2f(0.0f, PlotSize.Y),
		PlotOrigin + PlotSize, AxisColor);
	DrawLabel(OutDrawElements, LayerId + 2, AllottedGeometry,
		FVector2f(14.0f, PanelSize.Y - 15.0f), FVector2f(PanelSize.X - 28.0f, 15.0f),
		TEXT("1.00 = expected full health budget"), LabelColor, LabelFont);

	// Paint lines above the axes
	DrawCurve(Target, TargetColor, AllottedGeometry, OutDrawElements, LayerId + 3, PlotOrigin, PlotSize,
		LevelCount, HighestValue, true);
	DrawCurve(Before, BeforeColor, AllottedGeometry, OutDrawElements, LayerId + 5, PlotOrigin, PlotSize,
		LevelCount, HighestValue, false);
	DrawCurve(After, AfterColor, AllottedGeometry, OutDrawElements, LayerId + 7, PlotOrigin, PlotSize,
		LevelCount, HighestValue, false);

	DrawCurve(Unlucky, UnluckyColor, AllottedGeometry, OutDrawElements, LayerId + 9, PlotOrigin, PlotSize,
		LevelCount, HighestValue, true);

	return LayerId + 10;
}
