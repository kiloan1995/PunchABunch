// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABMainMenuWidget.generated.h"

class UPABButton;
class UPABDirectConnectWidget;
class UPABPlayMenuWidget;

/**
 * Main menu (WBP_PAB_MainMenu): the title and the main buttons. Play, Direct Connect and Settings open their
 * own menus (WBP_PAB_PlayMenu, WBP_PAB_DirectConnect, the shared WBP_PAB_Options) over it.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABMainMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Main Menu")
	TSubclassOf<UPABPlayMenuWidget> PlayMenuClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Main Menu")
	TSubclassOf<UPABDirectConnectWidget> DirectConnectClass;

	/** Test helper: -PABMenuPage=1 (play) / 2 (options) / 3 (direct connect) opens that menu right away. */
	void OpenStartPageFromCommandLine();

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> PlayButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> DirectConnectButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> QuitButton;

private:
	void OpenPlay();
	void OpenDirectConnect();
	void OpenOptions();
};
