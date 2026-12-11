// Copyright Punch A Bunch.
#include "UI/PABPlayMenuWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Core/PABGameInstance.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABWidgets.h"

UPABGameInstance* UPABPlayMenuWidget::GetGI() const
{
	return GetGameInstance<UPABGameInstance>();
}

void UPABPlayMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	HostButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->HostGame(); }
	});
	BackButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABMenuSubsystem* Menus = GetMenus()) { Menus->PopMenu(); }
	});
	RefreshButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->RefreshServers(); }
	});
}

void UPABPlayMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UPABGameInstance* GI = GetGI())
	{
		ListHandle = GI->OnServerListChanged.AddUObject(this, &UPABPlayMenuWidget::RebuildServerList);
	}
	RebuildServerList();
}

void UPABPlayMenuWidget::NativeDestruct()
{
	if (UPABGameInstance* GI = GetGI())
	{
		GI->OnServerListChanged.Remove(ListHandle);
	}
	ListHandle.Reset();
	Super::NativeDestruct();
}

void UPABPlayMenuWidget::NativeOnMenuShown()
{
	if (UPABGameInstance* GI = GetGI())
	{
		NameBox->SetText(FText::FromString(GI->PlayerName));
		GI->RefreshServers();
	}
}

void UPABPlayMenuWidget::CommitName()
{
	if (UPABGameInstance* GI = GetGI())
	{
		GI->SetPlayerName(NameBox->GetText().ToString());
	}
}

void UPABPlayMenuWidget::RebuildServerList()
{
	UPABGameInstance* GI = GetGI();
	if (!GI)
	{
		return;
	}
	StatusText->SetText(FText::FromString(GI->StatusText));
	RefreshButton->SetButtonEnabled(!GI->bSearching);
	ServerList->ClearChildren();
	const bool bEmpty = GI->FoundServers.Num() == 0;
	ServerListEmpty->SetVisibility(bEmpty ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ServerListEmpty->SetText(GI->bSearching ? NSLOCTEXT("PAB", "Searching", "Looking for wizards...")
		: NSLOCTEXT("PAB", "NoGames", "No games yet. Host one, or press Refresh."));
	if (!ServerEntryClass)
	{
		return;
	}
	for (int32 i = 0; i < GI->FoundServers.Num(); ++i)
	{
		const FPABServerEntry& E = GI->FoundServers[i];
		FString Caption = FString::Printf(TEXT("%s's arena    %d/%d    %d ms"), *E.HostName, E.Players, E.MaxPlayers, E.Ping);
		if (E.Version != UPABGameInstance::GetGameVersion())
		{
			Caption += FString::Printf(TEXT("    v%s"), E.Version.IsEmpty() ? TEXT("?") : *E.Version);
		}
		UPABButton* Entry = CreateWidget<UPABButton>(this, ServerEntryClass);
		Entry->SetCaption(Caption);
		Entry->OnClickedNative.AddWeakLambda(this, [this, i]()
		{
			CommitName();
			if (UPABGameInstance* G = GetGI()) { G->JoinServer(i); }
		});
		ServerList->AddChild(Entry);
	}
}
