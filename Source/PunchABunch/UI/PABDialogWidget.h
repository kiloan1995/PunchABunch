// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABDialogWidget.generated.h"

class UPABButton;
class UTextBlock;

/**
 * Modal message box (WBP_PAB_Dialog): title, message and an OK button over a dimmed screen.
 * One Blueprint for every message; UPABMenuSubsystem shows it above the menus.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABDialogWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	void SetContent(const FText& Title, const FText& Message);

	/** Called when the player presses OK. */
	TFunction<void()> OnConfirmed;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Dialog", meta = (BindWidget)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Dialog", meta = (BindWidget)) TObjectPtr<UTextBlock> MessageText;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Dialog", meta = (BindWidget)) TObjectPtr<UPABButton> OkButton;
};
