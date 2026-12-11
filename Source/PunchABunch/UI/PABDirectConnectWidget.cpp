// Copyright Punch A Bunch.
#include "UI/PABDirectConnectWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Core/PABGameInstance.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABWidgets.h"

UPABGameInstance* UPABDirectConnectWidget::GetGI() const
{
	return GetGameInstance<UPABGameInstance>();
}

void UPABDirectConnectWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ConnectButton->OnClickedNative.AddWeakLambda(this, [this]() { Connect(); });
	BackButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (UPABMenuSubsystem* Menus = GetMenus()) { Menus->PopMenu(); }
	});
	AddressBox->OnTextCommitted.AddDynamic(this, &UPABDirectConnectWidget::OnAddressCommitted);
}

void UPABDirectConnectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UPABGameInstance* GI = GetGI())
	{
		ListHandle = GI->OnServerListChanged.AddUObject(this, &UPABDirectConnectWidget::UpdateStatus);
	}
}

void UPABDirectConnectWidget::NativeDestruct()
{
	if (UPABGameInstance* GI = GetGI())
	{
		GI->OnServerListChanged.Remove(ListHandle);
	}
	ListHandle.Reset();
	Super::NativeDestruct();
}

void UPABDirectConnectWidget::NativeOnMenuShown()
{
	if (UPABGameInstance* GI = GetGI())
	{
		GI->StatusText.Reset();
		AddressBox->SetText(FText::FromString(GI->LastDirectAddress));
	}
	StatusText->SetText(FText::GetEmpty());
	if (LocalAddressText)
	{
		const FString Local = UPABGameInstance::GetLocalAddress();
		LocalAddressText->SetText(Local.IsEmpty() ? FText::GetEmpty()
			: FText::Format(NSLOCTEXT("PAB", "LocalAddress", "Hosting? Friends type your address: {0}"), FText::FromString(Local)));
	}
}

void UPABDirectConnectWidget::UpdateStatus()
{
	if (const UPABGameInstance* GI = GetGI())
	{
		StatusText->SetText(FText::FromString(GI->StatusText));
	}
}

void UPABDirectConnectWidget::Connect()
{
	if (UPABGameInstance* G = GetGI())
	{
		G->JoinByAddress(AddressBox->GetText().ToString());
	}
}

void UPABDirectConnectWidget::OnAddressCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter && IsMenuShown())
	{
		Connect();
	}
}
