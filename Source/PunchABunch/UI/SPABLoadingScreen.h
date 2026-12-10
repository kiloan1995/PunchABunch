// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Full-screen loading screen (Artboard/style_loadingscreen_01): black, with the painted night castle on top and a
 * gold spinner in the bottom right corner, 50 px from the viewport edges. ImageOpacity fades the picture and the
 * spinner in and out over the black; UPABLoadingScreenSubsystem drives it.
 */
class SPABLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPABLoadingScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	/** 0 = black, 1 = the loading image fully shown. */
	void SetImageOpacity(float InOpacity) { ImageOpacity = FMath::Clamp(InOpacity, 0.f, 1.f); }

private:
	FMargin GetSpinnerPadding() const;

	FSlateBrush ImageBrush;
	FSlateBrush SpinnerBrush;
	float ImageOpacity = 0.f;
	float SpinnerAngle = 0.f;
	/** Slate units -> viewport pixels (DPI scale), to keep the spinner margin at exactly 50 px. */
	float PixelScale = 1.f;
};
