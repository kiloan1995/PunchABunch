// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABPauseMenuWidget.generated.h"

class UPABButton;
class UPABOptionsWidget;

/** In-game pause menu (WBP_PAB_PauseMenu): resume / settings / leave, and its settings screen. Shown by the HUD. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABPauseMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	/** Fades the menu in on its pause page. */
	void Open();

protected:
	virtual void NativeOnInitialized() override;

	/** The pause page (hidden while the settings are shown). */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UWidget> PausePanel;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> ResumeButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> LeaveButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABOptionsWidget> Options;

private:
	/** Fades between the pause page and the settings screen. */
	void ShowOptions(bool bShow);
	void ApplyOptions(bool bShow);
};
