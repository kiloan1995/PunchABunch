// Copyright Punch A Bunch.
#include "UI/PABMenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "UI/PABMenuSubsystem.h"

namespace
{
	bool IsHiddenState(ESlateVisibility V)
	{
		return V == ESlateVisibility::Collapsed || V == ESlateVisibility::Hidden;
	}
}

UPABMenuSubsystem* UPABMenuWidget::GetMenus() const
{
	return UPABMenuSubsystem::Get(GetOwningPlayer());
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
	if (bInputBlocked)
	{
		bInputBlocked = false;
		SetVisibility(bShown ? VisibleState : ESlateVisibility::Collapsed);
	}
	TArray<TFunction<void()>> Callbacks = MoveTemp(HiddenCallbacks);
	for (TFunction<void()>& Callback : Callbacks)
	{
		Callback();
	}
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
	HiddenCallbacks.Reset(); // shown again before it was hidden: whatever waited for that no longer applies
	if (IsHiddenState(GetVisibility()))
	{
		SetVisibility(VisibleState);
		FadeAlpha = FadeIn ? 0.f : 1.f;
	}
	NativeOnMenuShown();
	if (IsConstructed())
	{
		PlayFadeIn(); // otherwise NativeConstruct fades it in
	}
}

void UPABMenuWidget::HideMenu(TFunction<void()> OnHidden)
{
	if (!bShown && !IsOnScreen())
	{
		if (OnHidden) { OnHidden(); }
		return;
	}
	bShown = false;
	if (OnHidden)
	{
		HiddenCallbacks.Add(MoveTemp(OnHidden));
	}
	if (!IsOnScreen())
	{
		OnFadedOut();
		return;
	}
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
		// Ignore clicks while fading out.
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
	Fade = EFade::None;
	if (bInputBlocked)
	{
		bInputBlocked = false;
	}
	else if (!IsHiddenState(GetVisibility()))
	{
		VisibleState = GetVisibility();
	}
	SetVisibility(ESlateVisibility::Collapsed);
	TArray<TFunction<void()>> Callbacks = MoveTemp(HiddenCallbacks);
	for (TFunction<void()>& Callback : Callbacks)
	{
		Callback();
	}
}
