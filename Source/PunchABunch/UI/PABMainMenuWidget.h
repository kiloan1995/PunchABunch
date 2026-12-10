// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABMainMenuWidget.generated.h"

class UEditableTextBox;
class UPanelWidget;
class UPABButton;
class UPABOptionsWidget;
class UTextBlock;
class UWidgetSwitcher;

/**
 * Main menu (WBP_PAB_MainMenu). MainColumn holds the title and the main buttons; Pages holds the
 * centred pages: 0 = nothing (main page), 1 = Play (host, LAN browser, join by IP), 2 = Options.
 * DialogLayer shows UPABGameInstance's info dialog over everything.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABMainMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	/** Button made for each server in the LAN list. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Main Menu")
	TSubclassOf<UPABButton> ServerEntryClass;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UWidget> MainColumn;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UWidgetSwitcher> Pages;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> PlayButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> QuitButton;

	// Play page
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UEditableTextBox> AddressBox;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> HostButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> JoinButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> BackButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> RefreshButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPanelWidget> ServerList;
	/** Shown instead of the list while it is empty. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> ServerListEmpty;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABOptionsWidget> Options;

	// Info dialog
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UWidget> DialogLayer;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> DialogTitle;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> DialogBody;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Main Menu", meta = (BindWidget)) TObjectPtr<UPABButton> DialogOkButton;

private:
	enum EPage { PageMain = 0, PagePlay = 1, PageOptions = 2 };

	/** Fades over to a page. */
	void ShowPage(int32 Page);
	void ApplyPage(int32 Page);
	void RebuildServerList();
	void UpdateDialog();
	void CommitName();
	class UPABGameInstance* GetGI() const;

	FDelegateHandle ListHandle;
};
