// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABPauseMenuWidget.generated.h"

class UBorder;
class UPABOptionsWidget;

/** In-game pause menu (resume / settings / leave) and its settings screen. Shown by the HUD. */
UCLASS()
class PUNCHABUNCH_API UPABPauseMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	/** Fades the menu in on its pause page. */
	void Open();

protected:
	virtual void BuildMenu() override;

private:
	/** Fades between the pause page and the settings screen. */
	void ShowOptions(bool bShow);
	void ApplyOptions(bool bShow);

	UPROPERTY(Transient) TObjectPtr<UBorder> PausePanel;
	UPROPERTY(Transient) TObjectPtr<UPABOptionsWidget> Options;
};
