// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABLoadingScreenWidget.generated.h"

/**
 * Full-screen loading screen (WBP_PAB_LoadingScreen, Artboard/style_loadingscreen_01). The look is the Widget
 * Blueprint's: usually a black backdrop with FadeContent (picture, spinner, ...) over it. UPABLoadingScreenSubsystem
 * drives it: FadeContent's render opacity goes 0 (black) -> 1 (fully shown) -> 0, and Spinner turns while it is up.
 *
 * The widget sits directly in the game viewport and survives map travel, so it is ticked by the subsystem
 * (UpdateLoading), not by the world. The root blocks clicks, so menus under the fade can't be used.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLoadingScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fade = 0 (black) .. 1 (content fully shown); DeltaTime turns the spinner. */
	void UpdateLoading(float Fade, float DeltaTime);

protected:
	virtual void NativeConstruct() override;

	/** Faded in over the black backdrop (picture, spinner, texts, ...). */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Loading", meta = (BindWidget))
	TObjectPtr<UWidget> FadeContent;

	/** Turned at SpinnerSpeed around its render transform pivot. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Loading", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Spinner;

	/** Degrees per second, clockwise (negative: counter-clockwise, 0: still). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Loading")
	float SpinnerSpeed = 300.f;

	/** Called whenever the fade changes, for extra Blueprint effects (0 = black, 1 = fully shown). */
	UFUNCTION(BlueprintImplementableEvent, Category = "PAB Loading")
	void OnFadeChanged(float Fade);

private:
	float SpinnerAngle = 0.f;
	float LastFade = -1.f;
};
