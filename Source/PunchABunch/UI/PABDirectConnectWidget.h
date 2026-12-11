// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "UI/PABMenuWidget.h"
#include "PABDirectConnectWidget.generated.h"

class UEditableTextBox;
class UPABButton;
class UTextBlock;

/** Direct Connect menu (WBP_PAB_DirectConnect): join a host by IP address or host name. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABDirectConnectWidget : public UPABMenuWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnMenuShown() override;

	/** The host's IP address or host name, with an optional ":port". Enter connects. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Direct Connect", meta = (BindWidget)) TObjectPtr<UEditableTextBox> AddressBox;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Direct Connect", meta = (BindWidget)) TObjectPtr<UPABButton> ConnectButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Direct Connect", meta = (BindWidget)) TObjectPtr<UPABButton> BackButton;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Direct Connect", meta = (BindWidget)) TObjectPtr<UTextBlock> StatusText;
	/** "Your address: ..." line, so a host can read out the address friends should type. */
	UPROPERTY(BlueprintReadOnly, Category = "PAB Direct Connect", meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> LocalAddressText;

private:
	void Connect();
	void UpdateStatus();
	UFUNCTION() void OnAddressCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	class UPABGameInstance* GetGI() const;

	FDelegateHandle ListHandle;
};
