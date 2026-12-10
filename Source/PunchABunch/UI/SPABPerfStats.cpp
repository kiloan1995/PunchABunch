// Copyright Punch A Bunch.
#include "UI/SPABPerfStats.h"

#include "DynamicRHI.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "RenderTimer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float MsThreshold = 33.f;
	constexpr float FpsThreshold = 30.f;
	/** Width of the white-to-black fade below / above the threshold. */
	constexpr float MsFade = 2.f;
	constexpr float FpsFade = 3.f;
	constexpr float BoxGap = 50.f;
	constexpr float TextRefreshInterval = 0.2f;
}

void SPABPerfStats::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);

	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 12); // Roboto
	const FSlateFontInfo BoldFont = FCoreStyle::GetDefaultFontStyle("Bold", 12);
	// Labels (CPU, GPU, Frame, FPS) are bold; numbers and the ms unit are regular.
	static const TCHAR* Parts[Num][NumParts] =
	{
		{ TEXT(""), TEXT(""), TEXT(" FPS") },
		{ TEXT("CPU "), TEXT(""), TEXT(" ms") },
		{ TEXT("GPU "), TEXT(""), TEXT(" ms") },
		{ TEXT("Frame "), TEXT(""), TEXT(" ms") },
	};
	// Widest number each box can show (3 digits), so the boxes keep a fixed width.
	static const TCHAR* WidestNumber[Num] = { TEXT("999"), TEXT("999.9"), TEXT("999.9"), TEXT("999.9") };
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 i = 0; i < Num; ++i)
	{
		const float Width = Measure->Measure(Parts[i][Prefix], BoldFont).X
			+ Measure->Measure(WidestNumber[i], Font).X
			+ Measure->Measure(Parts[i][Suffix], i == Fps ? BoldFont : Font).X;
		TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
		for (int32 p = 0; p < NumParts; ++p)
		{
			Line->AddSlot()
				.AutoWidth()
				[
					SAssignNew(Texts[i][p], STextBlock)
					.Font(p == Prefix || (p == Suffix && i == Fps) ? BoldFont : Font)
					.Text(FText::FromString(Parts[i][p]))
					.ColorAndOpacity(FLinearColor::White)
				];
		}
		Row->AddSlot()
			.AutoWidth()
			.Padding(FMargin(i == 0 ? 0.f : BoxGap, 0.f, 0.f, 0.f))
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.5f))
				.Padding(FMargin(4.f, 2.f))
				[
					SNew(SBox)
					.WidthOverride(FMath::CeilToFloat(Width))
					[
						Line
					]
				]
			];
	}

	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Top)
	[
		Row
	];
}

void SPABPerfStats::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	const float FrameMs = InDeltaTime * 1000.f;
	const float Raw[Num] =
	{
		InDeltaTime > 0.f ? 1.f / InDeltaTime : 0.f,
		FPlatformTime::ToMilliseconds(GGameThreadTime),
		FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
		FrameMs,
	};
	// Smooth over roughly a quarter second so the numbers are readable.
	const float Alpha = FMath::Clamp(InDeltaTime / 0.25f, 0.f, 1.f);
	for (int32 i = 0; i < Num; ++i)
	{
		Values[i] = Values[i] <= 0.f ? Raw[i] : FMath::Lerp(Values[i], Raw[i], Alpha);
	}

	TextRefresh -= InDeltaTime;
	if (TextRefresh > 0.f)
	{
		return;
	}
	TextRefresh = TextRefreshInterval;

	for (int32 i = 0; i < Num; ++i)
	{
		float Redness; // 0 = white, 1 = red
		if (i == Fps)
		{
			Texts[i][Number]->SetText(FText::FromString(FString::Printf(TEXT("%.0f"), Values[i])));
			Redness = FMath::Clamp((FpsThreshold + FpsFade - Values[i]) / FpsFade, 0.f, 1.f);
		}
		else
		{
			Texts[i][Number]->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), Values[i])));
			Redness = FMath::Clamp((Values[i] - (MsThreshold - MsFade)) / MsFade, 0.f, 1.f);
		}
		const FLinearColor Color = FMath::Lerp(FLinearColor::White, FLinearColor::Red, Redness);
		for (int32 p = 0; p < NumParts; ++p)
		{
			Texts[i][p]->SetColorAndOpacity(Color);
		}
	}
}
