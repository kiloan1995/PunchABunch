// Copyright Punch A Bunch.
#include "UI/PABMenuWidget.h"

#include "Animation/WidgetAnimation.h"

namespace
{
	bool IsHiddenState(ESlateVisibility V)
	{
		return V == ESlateVisibility::Collapsed || V == ESlateVisibility::Hidden;
	}
}

void UPABMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	bShown = !IsHiddenState(GetVisibility());
	FadeAlpha = FadeIn ? 0.f : 1.f;
	if (bShown)
	{
		PlayFadeIn();
	}
}

void UPABMenuWidget::NativeDestruct()
{
	// Leave the menu in its final state if it goes away mid-fade.
	Fade = EFade::None;
	TArray<TFunction<void()>> Switches = MoveTemp(PendingSwitches);
	for (TFunction<void()>& Switch : Switches)
	{
		Switch();
	}
	if (bInputBlocked)
	{
		bInputBlocked = false;
		SetVisibility(bHideAfterFade ? ESlateVisibility::Collapsed : VisibleState);
	}
	bHideAfterFade = false;
	Super::NativeDestruct();
}

float UPABMenuWidget::GetFadeAlpha() const
{
	if (FadeIn && IsAnimationPlaying(FadeIn))
	{
		const float End = FadeIn->GetEndTime();
		return End > 0.f ? FMath::Clamp(GetAnimationCurrentTime(FadeIn) / End, 0.f, 1.f) : 1.f;
	}
	return FadeAlpha;
}

void UPABMenuWidget::ShowMenu()
{
	bShown = true;
	bHideAfterFade = false;
	if (IsHiddenState(GetVisibility()))
	{
		SetVisibility(VisibleState);
		FadeAlpha = FadeIn ? 0.f : 1.f;
	}
	if (!IsConstructed())
	{
		return; // NativeConstruct fades it in
	}
	if (Fade == EFade::Out && PendingSwitches.Num() > 0)
	{
		return; // the switch fades back in by itself
	}
	PlayFadeIn();
}

void UPABMenuWidget::HideMenu()
{
	if (!bShown)
	{
		return;
	}
	bShown = false;
	if (!IsOnScreen())
	{
		if (!IsHiddenState(GetVisibility()))
		{
			VisibleState = GetVisibility();
		}
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	bHideAfterFade = true;
	PlayFadeOut();
}

void UPABMenuWidget::SwitchMenu(TFunction<void()> Apply)
{
	if (!Apply)
	{
		return;
	}
	if (!bShown || !IsOnScreen())
	{
		Apply();
		return;
	}
	PendingSwitches.Add(MoveTemp(Apply));
	PlayFadeOut();
}

bool UPABMenuWidget::IsOnScreen() const
{
	return IsConstructed() && FadeIn && !IsHiddenState(GetVisibility());
}

void UPABMenuWidget::PlayFadeIn()
{
	if (bInputBlocked)
	{
		bInputBlocked = false;
		SetVisibility(VisibleState);
	}
	if (!FadeIn)
	{
		Fade = EFade::None;
		return;
	}
	Fade = EFade::In;
	if (IsAnimationPlaying(FadeIn))
	{
		PlayAnimationForward(FadeIn); // turns a running fade-out around where it is
	}
	else if (FadeAlpha >= 1.f)
	{
		Fade = EFade::None;
	}
	else
	{
		PlayAnimation(FadeIn, FadeAlpha * FadeIn->GetEndTime(), 1, EUMGSequencePlayMode::Forward);
	}
}

void UPABMenuWidget::PlayFadeOut()
{
	if (!bInputBlocked)
	{
		// Ignore clicks until the next screen fades in.
		VisibleState = GetVisibility();
		bInputBlocked = true;
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	Fade = EFade::Out;
	if (IsAnimationPlaying(FadeIn))
	{
		PlayAnimationReverse(FadeIn); // turns a running fade-in around where it is
	}
	else if (GetFadeAlpha() <= 0.f)
	{
		OnFadedOut();
	}
	else
	{
		PlayAnimation(FadeIn, 0.f, 1, EUMGSequencePlayMode::Reverse);
	}
}

void UPABMenuWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);
	if (Animation != FadeIn)
	{
		return;
	}
	if (Fade == EFade::In)
	{
		FadeAlpha = 1.f;
		Fade = EFade::None;
	}
	else if (Fade == EFade::Out)
	{
		FadeAlpha = 0.f;
		OnFadedOut();
	}
}

void UPABMenuWidget::OnFadedOut()
{
	TArray<TFunction<void()>> Switches = MoveTemp(PendingSwitches);
	for (TFunction<void()>& Switch : Switches)
	{
		Switch();
	}
	if (PendingSwitches.Num() > 0)
	{
		OnFadedOut(); // a switch queued another one: apply it too while still faded out
		return;
	}
	if (bHideAfterFade)
	{
		bHideAfterFade = false;
		bInputBlocked = false;
		Fade = EFade::None;
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	if (bInputBlocked)
	{
		bInputBlocked = false;
		SetVisibility(VisibleState);
	}
	Fade = EFade::In;
	// Usually called from the fade-out's finish callback: its state is stopped and pending delete,
	// so PlayAnimation starts a fresh state right away (QueuePlay* would wait for a later widget tick).
	PlayAnimation(FadeIn, 0.f, 1, EUMGSequencePlayMode::Forward);
}
