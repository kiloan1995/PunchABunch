// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;

/**
 * Always-on performance readout in the top left corner: FPS, game thread CPU ms, GPU ms, frame ms.
 * A value fades from white to black as it crosses its threshold (33 ms / 30 fps).
 */
class SPABPerfStats : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPABPerfStats) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	enum EStat { Fps, Cpu, Gpu, Frame, Num };

	/** Per box: bold label, regular number, bold unit. */
	enum EPart { Prefix, Number, Suffix, NumParts };
	TSharedPtr<STextBlock> Texts[Num][NumParts];
	/** Exponentially smoothed values. */
	float Values[Num] = {};
	float TextRefresh = 0.f;
};
