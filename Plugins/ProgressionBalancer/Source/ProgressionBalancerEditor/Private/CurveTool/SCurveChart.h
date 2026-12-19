#pragma once

#include "Widgets/SLeafWidget.h"

// Draws the curves, one point per level
class SCurveChart : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCurveChart) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	// Pass an empty list to hide a curve
	void SetCurves(const TArray<float>& InTarget, const TArray<float>& InBefore, const TArray<float>& InAfter, const TArray<float>& InUnlucky = {});

	// Where a value lands, with 0,0 at the top left
	static FVector2f GetPointOnChart(int32 LevelIndex, int32 LevelCount, float Value, float HighestValue, FVector2f ChartSize);

	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	void DrawCurve(const TArray<float>& Values, const FLinearColor& Color, const FGeometry& AllottedGeometry,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, FVector2f PlotOrigin, FVector2f PlotSize,
		int32 LevelCount, float HighestValue, bool bDashed) const;

	TArray<float> Target;
	TArray<float> Before;
	TArray<float> After;
	TArray<float> Unlucky;
};
