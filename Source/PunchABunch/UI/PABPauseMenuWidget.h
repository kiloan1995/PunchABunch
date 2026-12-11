// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABPauseMenuWidget.generated.h"

class UPABButton;

/**
 * In-game pause menu (WBP_PAB_PauseMenu): resume / settings / leave. The HUD opens it through
 * UPABMenuSubsystem while the player controller's menu is open; Settings opens the shared Options menu.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABPauseMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> ResumeButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Pause", meta = (BindWidget)) TObjectPtr<UPABButton> LeaveButton;
};
