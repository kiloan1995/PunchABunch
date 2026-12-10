// Copyright Punch A Bunch.
#include "UI/PABLoadingScreenWidget.h"

#include "Components/Widget.h"

void UPABLoadingScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Covers everything below it and takes the clicks.
	SetVisibility(ESlateVisibility::Visible);
}

void UPABLoadingScreenWidget::UpdateLoading(float Fade, float DeltaTime)
{
	Fade = FMath::Clamp(Fade, 0.f, 1.f);
	if (Spinner && SpinnerSpeed != 0.f)
	{
		SpinnerAngle = FMath::Fmod(SpinnerAngle + SpinnerSpeed * DeltaTime, 360.f);
		Spinner->SetRenderTransformAngle(SpinnerAngle);
	}
	if (Fade != LastFade)
	{
		LastFade = Fade;
		if (FadeContent)
		{
			FadeContent->SetRenderOpacity(Fade);
		}
		OnFadeChanged(Fade);
	}
}
