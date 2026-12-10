// Copyright Punch A Bunch.
#include "UI/PABMainMenuWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PABGameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABWidgets.h"

UPABGameInstance* UPABMainMenuWidget::GetGI() const
{
	return GetGameInstance<UPABGameInstance>();
}

void UPABMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	PlayButton->OnClickedNative.AddWeakLambda(this, [this]() { ShowPage(PagePlay); });
	SettingsButton->OnClickedNative.AddWeakLambda(this, [this]() { ShowPage(PageOptions); });
	QuitButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	});
	HostButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->HostGame(); }
	});
	JoinButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->JoinByAddress(AddressBox->GetText().ToString().TrimStartAndEnd()); }
	});
	BackButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		ShowPage(PageMain);
	});
	RefreshButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->RefreshServers(); }
	});
	DialogOkButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (UPABGameInstance* G = GetGI()) { G->CloseInfoDialog(); }
	});
	Options->OnBack = [this]() { ShowPage(PageMain); };

	if (UPABGameInstance* GI = GetGI())
	{
		NameBox->SetText(FText::FromString(GI->PlayerName));
		ListHandle = GI->OnServerListChanged.AddUObject(this, &UPABMainMenuWidget::RebuildServerList);
	}
	// Test helper: -PABMenuPage=1 (play) / 2 (options) opens a page directly.
	int32 StartPage = PageMain;
	FParse::Value(FCommandLine::Get(), TEXT("PABMenuPage="), StartPage);
	ApplyPage(FMath::Clamp(StartPage, 0, 2));
	RebuildServerList();
}

void UPABMainMenuWidget::NativeDestruct()
{
	if (UPABGameInstance* GI = GetGI())
	{
		GI->OnServerListChanged.Remove(ListHandle);
	}
	Super::NativeDestruct();
}

void UPABMainMenuWidget::CommitName()
{
	if (UPABGameInstance* GI = GetGI())
	{
		const FString Name = NameBox->GetText().ToString().TrimStartAndEnd().Left(16);
		if (!Name.IsEmpty())
		{
			GI->PlayerName = Name;
		}
	}
}

void UPABMainMenuWidget::UpdateDialog()
{
	const UPABGameInstance* GI = GetGI();
	const bool bShow = GI && !GI->DialogMessage.IsEmpty();
	DialogLayer->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		DialogTitle->SetText(FText::FromString(GI->DialogTitle));
		DialogBody->SetText(FText::FromString(GI->DialogMessage));
	}
}

void UPABMainMenuWidget::ShowPage(int32 Page)
{
	SwitchMenu([this, Page]() { ApplyPage(Page); });
}

void UPABMainMenuWidget::ApplyPage(int32 Page)
{
	Pages->SetActiveWidgetIndex(Page);
	MainColumn->SetVisibility(Page == PageMain ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	Pages->SetVisibility(Page == PageMain ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	if (Page == PagePlay)
	{
		if (UPABGameInstance* G = GetGI())
		{
			G->RefreshServers();
		}
	}
	else if (Page == PageOptions)
	{
		Options->Refresh();
	}
}

void UPABMainMenuWidget::RebuildServerList()
{
	UpdateDialog();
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
