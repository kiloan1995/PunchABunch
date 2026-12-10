// Copyright Punch A Bunch.
#include "UI/PABMenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "MovieScene.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Tracks/MovieSceneFloatTrack.h"

namespace
{
	bool IsHiddenState(ESlateVisibility V)
	{
		return V == ESlateVisibility::Collapsed || V == ESlateVisibility::Hidden;
	}
}

bool UPABMenuWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildMenu();
	}
	return bResult;
}

void UPABMenuWidget::CreateFadeAnimation()
{
	// What the UMG designer makes for a fade, built in code since the menus have no Blueprint:
	// a render opacity track bound to the user widget itself (the root binding).
	FadeAnim = NewObject<UWidgetAnimation>(this, TEXT("MenuFade"), RF_Transient);
	UMovieScene* Scene = NewObject<UMovieScene>(FadeAnim, NAME_None, RF_Transient);
	FadeAnim->MovieScene = Scene;

	const FFrameRate TickRate(24000, 1);
	Scene->SetTickResolutionDirectly(TickRate);
	Scene->SetDisplayRate(FFrameRate(60, 1));
	const FFrameNumber End = (FadeTime * TickRate).RoundToFrame();
	Scene->SetPlaybackRange(FFrameNumber(0), End.Value);

	const FGuid Binding = Scene->AddPossessable(GetName(), GetClass());
	FadeAnim->BindPossessableObject(Binding, *this, this);

	UMovieSceneFloatTrack* Track = Scene->AddTrack<UMovieSceneFloatTrack>(Binding);
	Track->SetPropertyNameAndPath(TEXT("RenderOpacity"), TEXT("RenderOpacity"));
	UMovieSceneFloatSection* Section = CastChecked<UMovieSceneFloatSection>(Track->CreateNewSection());
	Section->SetRange(TRange<FFrameNumber>::All());
	Section->GetChannel().AddLinearKey(FFrameNumber(0), 0.f);
	Section->GetChannel().AddLinearKey(End, 1.f);
	Track->AddSection(*Section);
}

void UPABMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!FadeAnim)
	{
		CreateFadeAnimation();
	}
	bShown = !IsHiddenState(GetVisibility());
	if (bShown)
	{
		SetRenderOpacity(0.f);
		FadeIn();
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
	SetRenderOpacity(1.f);
}

void UPABMenuWidget::ShowMenu()
{
	bShown = true;
	bHideAfterFade = false;
	if (IsHiddenState(GetVisibility()))
	{
		SetVisibility(VisibleState);
		SetRenderOpacity(0.f);
	}
	if (!IsConstructed())
	{
		return; // NativeConstruct fades it in
	}
	if (Fade == EFade::Out && PendingSwitches.Num() > 0)
	{
		return; // the switch fades back in by itself
	}
	FadeIn();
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
	FadeOut();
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
	FadeOut();
}

bool UPABMenuWidget::IsOnScreen() const
{
	return IsConstructed() && FadeAnim && !IsHiddenState(GetVisibility());
}

void UPABMenuWidget::FadeIn()
{
	if (bInputBlocked)
	{
		bInputBlocked = false;
		SetVisibility(VisibleState);
	}
	Fade = EFade::In;
	if (IsAnimationPlaying(FadeAnim))
	{
		PlayAnimationForward(FadeAnim); // turns a running fade-out around where it is
	}
	else if (GetRenderOpacity() >= 1.f)
	{
		Fade = EFade::None;
	}
	else
	{
		PlayAnimation(FadeAnim, GetRenderOpacity() * FadeTime, 1, EUMGSequencePlayMode::Forward);
	}
}

void UPABMenuWidget::FadeOut()
{
	if (!bInputBlocked)
	{
		// Ignore clicks until the next screen fades in.
		VisibleState = GetVisibility();
		bInputBlocked = true;
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	Fade = EFade::Out;
	if (IsAnimationPlaying(FadeAnim))
	{
		PlayAnimationReverse(FadeAnim); // turns a running fade-in around where it is
	}
	else if (GetRenderOpacity() <= 0.f)
	{
		OnFadedOut();
	}
	else
	{
		PlayAnimation(FadeAnim, 0.f, 1, EUMGSequencePlayMode::Reverse);
	}
}

void UPABMenuWidget::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);
	if (Animation != FadeAnim)
	{
		return;
	}
	if (Fade == EFade::In)
	{
		Fade = EFade::None;
	}
	else if (Fade == EFade::Out)
	{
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
	PlayAnimation(FadeAnim, 0.f, 1, EUMGSequencePlayMode::Forward);
}
