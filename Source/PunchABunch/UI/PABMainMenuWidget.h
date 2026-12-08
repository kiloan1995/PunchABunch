// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABMainMenuWidget.generated.h"

class UEditableTextBox;
class UTextBlock;
class UVerticalBox;

UCLASS()
class PUNCHABUNCH_API UPABMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	virtual void NativeDestruct() override;

private:
	void Build();
	void RebuildServerList();
	void CommitName();
	class UPABGameInstance* GetGI() const;

	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameBox;
	UPROPERTY(Transient) TObjectPtr<UEditableTextBox> AddressBox;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> ServerList;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StatusText;
	FDelegateHandle ListHandle;
};
