// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABPlayMenuWidget.generated.h"

class UEditableTextBox;
class UPanelWidget;
class UPABButton;
class UTextBlock;

/** Play menu (WBP_PAB_PlayMenu): wizard name, host a game, and the LAN game browser. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABPlayMenuWidget : public UPABMenuWidget
{
	GENERATED_BODY()

public:
	/** Button made for each server in the LAN list. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PAB Play Menu")
	TSubclassOf<UPABButton> ServerEntryClass;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMenuShown() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UPABButton> HostButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UPABButton> BackButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UPABButton> RefreshButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UPanelWidget> ServerList;
	/** Shown instead of the list while it is empty. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> ServerListEmpty;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Play Menu", meta = (BindWidget)) TObjectPtr<UTextBlock> StatusText;

private:
	void RebuildServerList();
	void CommitName();
	class UPABGameInstance* GetGI() const;

	FDelegateHandle ListHandle;
};
