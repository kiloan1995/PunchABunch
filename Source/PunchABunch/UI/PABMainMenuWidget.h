// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABMainMenuWidget.generated.h"

class UEditableTextBox;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;
class UPABOptionsWidget;
class UPABButton;

/** Main menu with pages: Main (Play / Options / Quit), Play (host, LAN browser, join by IP) and Options. */
UCLASS()
class PUNCHABUNCH_API UPABMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	virtual void NativeDestruct() override;

private:
	enum EPage { PageMain = 0, PagePlay = 1, PageOptions = 2 };

	void Build();
	UWidget* BuildMainPage();
	UWidget* BuildPlayPage();
	void ShowPage(int32 Page);
	void RebuildServerList();
	/** Info dialog (UPABGameInstance::DialogTitle / DialogMessage) over the whole menu, with an OK button. */
	UWidget* BuildDialog();
	void UpdateDialog();
	void CommitName();
	class UPABGameInstance* GetGI() const;

	UPROPERTY(Transient) TObjectPtr<UWidgetSwitcher> Pages;
	/** Game title + ribbon: shown with the main page only (the other pages carry their own plaque). */
	UPROPERTY(Transient) TObjectPtr<UWidget> TitleBlock;
	UPROPERTY(Transient) TObjectPtr<UWidget> MainColumn;
	UPROPERTY(Transient) TObjectPtr<UWidget> CenterPages;
	UPROPERTY(Transient) TObjectPtr<UPABOptionsWidget> Options;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> AddressBox;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> ServerList;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
	UPROPERTY(Transient) TObjectPtr<UPABButton> RefreshButton;
	UPROPERTY(Transient) TObjectPtr<UWidget> DialogLayer;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> DialogTitleText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> DialogBodyText;
	FDelegateHandle ListHandle;
};
