// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABMenuWidget.generated.h"

class UWidgetAnimation;

/**
 * Master class of every menu. The look is the Widget Blueprint's; this class fades the menu with the
 * Blueprint's FadeIn animation (played forward to show, backward to hide): in when it is added to the screen,
 * and out-switch-in when it changes screens (SwitchMenu). Clicks are ignored while the menu fades out.
 * Without a FadeIn animation, menus switch instantly.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Makes the menu visible and fades it in. */
	void ShowMenu();
	/** Fades the menu out, then collapses it. */
	void HideMenu();
	/** True while shown or fading in (false once HideMenu was called). */
	bool IsMenuShown() const { return bShown; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	/**
	 * Switches screens with a fade: the menu fades out, Apply runs, the menu fades back in.
	 * Runs Apply at once when the menu is not on screen yet (e.g. while it is being set up).
	 */
	void SwitchMenu(TFunction<void()> Apply);

	/** Fade of the whole menu: 0 = hidden, end = fully shown (usually the root widget's render opacity). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "PAB Menu", meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FadeIn;

private:
	enum class EFade : uint8 { None, In, Out };

	void PlayFadeIn();
	void PlayFadeOut();
	/** Runs the pending switches, then fades back in or collapses. */
	void OnFadedOut();
	bool IsOnScreen() const;
	/** Where the fade stands, 0 (hidden) .. 1 (shown). */
	float GetFadeAlpha() const;

	EFade Fade = EFade::None;
	bool bShown = true;
	/** Fade state while FadeIn is not playing: 1 after a finished fade-in, 0 after a fade-out. */
	float FadeAlpha = 0.f;
	/** Collapse instead of fading back in once the fade-out ends. */
	bool bHideAfterFade = false;
	/** Visibility to restore after a fade-out made the menu ignore clicks. */
	ESlateVisibility VisibleState = ESlateVisibility::SelfHitTestInvisible;
	bool bInputBlocked = false;
	/** Screen changes to apply once the fade-out ends, in call order. */
	TArray<TFunction<void()>> PendingSwitches;
};
