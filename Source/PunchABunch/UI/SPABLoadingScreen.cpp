// Copyright Punch A Bunch.
#include "UI/SPABLoadingScreen.h"

#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Core/PABAssets.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"

namespace
{
	/** Distance of the spinner from the right and bottom viewport edges, in pixels. */
	constexpr float SpinnerMarginPx = 50.f;
	/** Spinner size in UI units (scales with the UI like the menus). */
	constexpr float SpinnerSize = 96.f;
	/** Degrees per second, clockwise. */
	constexpr float SpinnerSpeed = 300.f;
}

void SPABLoadingScreen::Construct(const FArguments& InArgs)
{
	// Covers everything below it and takes the clicks, so menus under the fade can't be used.
	SetVisibility(EVisibility::Visible);

	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	if (UTexture2D* Image = Assets ? Assets->LoadingScreenImage.Get() : nullptr)
	{
		ImageBrush.SetResourceObject(Image);
		ImageBrush.ImageSize = FVector2D(Image->GetSizeX(), Image->GetSizeY());
	}
	else
	{
		ImageBrush = *FCoreStyle::Get().GetBrush("WhiteBrush"); // no picture: plain night blue
		ImageBrush.TintColor = FSlateColor(FLinearColor(0.03f, 0.02f, 0.1f, 1.f));
		ImageBrush.ImageSize = FVector2D(1920.f, 1080.f);
	}
	if (UTexture2D* Spinner = Assets ? Assets->LoadingSpinner.Get() : nullptr)
	{
		SpinnerBrush.SetResourceObject(Spinner);
		SpinnerBrush.ImageSize = FVector2D(SpinnerSize);
	}
	else
	{
		SpinnerBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
	}

	TSharedRef<SImage> Spinner = SNew(SImage)
		.Image(&SpinnerBrush)
		.ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, ImageOpacity)); })
		.RenderTransformPivot(FVector2D(0.5f))
		.RenderTransform_Lambda([this]() { return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(SpinnerAngle)))); });

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor::Black)
		.Padding(0.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFill)
				[
					SNew(SImage)
					.Image(&ImageBrush)
					.ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, ImageOpacity)); })
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(TAttribute<FMargin>::CreateSP(this, &SPABLoadingScreen::GetSpinnerPadding))
			[
				SNew(SBox)
				.WidthOverride(SpinnerSize)
				.HeightOverride(SpinnerSize)
				[
					Spinner
				]
			]
		]
	];
}

void SPABLoadingScreen::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	PixelScale = FMath::Max(AllottedGeometry.Scale, 0.01f);
	SpinnerAngle = FMath::Fmod(SpinnerAngle + SpinnerSpeed * FMath::Min(InDeltaTime, 0.1f), 360.f);
}

FMargin SPABLoadingScreen::GetSpinnerPadding() const
{
	const float Margin = SpinnerMarginPx / PixelScale;
	return FMargin(0.f, 0.f, Margin, Margin);
}
