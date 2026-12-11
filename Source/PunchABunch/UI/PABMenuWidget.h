// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABMenuWidget.generated.h"

class UPABMenuSubsystem;
class UWidgetAnimation;

/**
 * Master class of every menu screen and dialog. Each menu is its own Widget Blueprint, added to the viewport
 * by UPABMenuSubsystem (one instance per class and world: e.g. the one Options screen is reused by the main
 * menu, the lobby and the pause menu). This class fades the menu with the Blueprint's FadeIn animation
 * (played forward to show, backward to hide). Clicks are ignored while the menu fades out.
 * Without a FadeIn animation, menus switch instantly.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Makes the menu visible and fades it in. */
	void ShowMenu();
	/** Fades the menu out, then collapses it and runs OnHidden (at once if it is not on screen). */
	void HideMenu(TFunction<void()> OnHidden = nullptr);
	/** True while shown or fading in (false once HideMenu was called). */
	bool IsMenuShown() const { return bShown; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	/** Called by ShowMenu, before the fade-in: refresh what the menu shows. */
	virtual void NativeOnMenuShown() {}

	/** The owning player's menu stack. */
	UPABMenuSubsystem* GetMenus() const;

	/** Fade of the whole menu: 0 = hidden, end = fully shown (usually the root widget's render opacity). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "PAB Menu", meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FadeIn;

private:
	enum class EFade : uint8 { None, In, Out };

	void PlayFadeIn();
	void PlayFadeOut();
	/** Collapses the menu and runs the OnHidden callbacks. */
	void OnFadedOut();
	bool IsOnScreen() const;
	/** Where the fade stands, 0 (hidden) .. 1 (shown). */
	float GetFadeAlpha() const;

	EFade Fade = EFade::None;
	bool bShown = true;
	/** Fade state while FadeIn is not playing: 1 after a finished fade-in, 0 after a fade-out. */
	float FadeAlpha = 0.f;
	/** Visibility to restore after a fade-out made the menu ignore clicks. */
	ESlateVisibility VisibleState = ESlateVisibility::SelfHitTestInvisible;
	bool bInputBlocked = false;
	/** HideMenu callbacks waiting for the fade-out to end. */
	TArray<TFunction<void()>> HiddenCallbacks;
};
