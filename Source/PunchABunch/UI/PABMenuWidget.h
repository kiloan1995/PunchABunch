// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABMenuWidget.generated.h"

class UWidgetAnimation;

/**
 * Master class of every menu. Builds the widget tree once in BuildMenu() and fades the menu with a
 * widget animation (render opacity 0 -> 1 over FadeTime, 100 ms): in when it is added to the screen,
 * and out-switch-in when it changes screens (SwitchMenu). Clicks are ignored while the menu fades out.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr float FadeTime = 0.1f;

	virtual bool Initialize() override;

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

	/** Builds the widget tree (called once, from Initialize). */
	virtual void BuildMenu() {}

	/**
	 * Switches screens with a fade: the menu fades out, Apply runs, the menu fades back in.
	 * Runs Apply at once when the menu is not on screen yet (e.g. while it is being built).
	 */
	void SwitchMenu(TFunction<void()> Apply);

private:
	enum class EFade : uint8 { None, In, Out };

	/** Builds FadeAnim: one render opacity track on this widget, 0 at the start, 1 at the end. */
	void CreateFadeAnimation();
	void FadeIn();
	void FadeOut();
	/** Runs the pending switches, then fades back in or collapses. */
	void OnFadedOut();
	bool IsOnScreen() const;

	UPROPERTY(Transient) TObjectPtr<UWidgetAnimation> FadeAnim;

	EFade Fade = EFade::None;
	bool bShown = true;
	/** Collapse instead of fading back in once the fade-out ends. */
	bool bHideAfterFade = false;
	/** Visibility to restore after a fade-out made the menu ignore clicks. */
	ESlateVisibility VisibleState = ESlateVisibility::SelfHitTestInvisible;
	bool bInputBlocked = false;
	/** Screen changes to apply once the fade-out ends, in call order. */
	TArray<TFunction<void()>> PendingSwitches;
};
