// Copyright Punch A Bunch.
#include "UI/PABMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PABGameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABUIStyle.h"

UPABGameInstance* UPABMainMenuWidget::GetGI() const
{
	return GetGameInstance<UPABGameInstance>();
}

bool UPABMainMenuWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Build();
	}
	return bResult;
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

void UPABMainMenuWidget::Build()
{
	UWidgetTree* T = WidgetTree;
	UCanvasPanel* Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	T->RootWidget = Root;

	// Title
	UVerticalBox* TitleBox = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TitleBox->AddChildToVerticalBox(PABUI::Text(T, TEXT("Punch A Bunch"), 88, PABUI::Gold, true))->SetHorizontalAlignment(HAlign_Center);
	TitleBox->AddChildToVerticalBox(PABUI::Text(T, TEXT("~ The Broomstick Brawl ~"), 28, PABUI::Ink, true))->SetHorizontalAlignment(HAlign_Center);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(TitleBox);
		S->SetAnchors(FAnchors(0.5f, 0.f));
		S->SetAlignment(FVector2D(0.5f, 0.f));
		S->SetPosition(FVector2D(0.f, 30.f));
		S->SetAutoSize(true);
	}

	Pages = T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	Pages->AddChild(BuildMainPage());
	Pages->AddChild(BuildPlayPage());
	Options = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	Options->OnBack = [this]() { ShowPage(PageMain); };
	Pages->AddChild(Options);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Pages);
		S->SetAnchors(FAnchors(0.5f, 0.6f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetAutoSize(true);
	}

	UTextBlock* Help = PABUI::Text(T,
		TEXT("Steer with the mouse  -  Hold W to fly  -  Space: Spark Burst  -  LMB / RMB: gadget  -  Stay over the arena!"),
		14, PABUI::Ink, true);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Help);
		S->SetAnchors(FAnchors(0.5f, 1.f));
		S->SetAlignment(FVector2D(0.5f, 1.f));
		S->SetPosition(FVector2D(0.f, -16.f));
		S->SetAutoSize(true);
	}

	if (UPABGameInstance* GI = GetGI())
	{
		ListHandle = GI->OnServerListChanged.AddUObject(this, &UPABMainMenuWidget::RebuildServerList);
	}
	// Test helper: -PABMenuPage=1 (play) / 2 (options) opens a page directly.
	int32 StartPage = PageMain;
	FParse::Value(FCommandLine::Get(), TEXT("PABMenuPage="), StartPage);
	ShowPage(FMath::Clamp(StartPage, 0, 2));
	RebuildServerList();
}

UWidget* UPABMainMenuWidget::BuildMainPage()
{
	UWidgetTree* T = WidgetTree;
	UBorder* Panel = PABUI::Panel(T, PABUI::Parchment, 28.f, 28.f);
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(V);
	auto Add = [T, V](UPABButton* B)
	{
		V->AddChildToVerticalBox(PABUI::Sized(T, B, 380.f, 68.f))->SetPadding(FMargin(0.f, 7.f));
	};
	Add(UPABButton::Make(T, TEXT("Play"), 30, PABUI::ButtonGreen, [this]() { ShowPage(PagePlay); }));
	Add(UPABButton::Make(T, TEXT("Options"), 26, PABUI::ButtonBlue, [this]() { ShowPage(PageOptions); }));
	Add(UPABButton::Make(T, TEXT("Quit"), 24, PABUI::WaxRed, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}));
	return Panel;
}

UWidget* UPABMainMenuWidget::BuildPlayPage()
{
	UWidgetTree* T = WidgetTree;
	UPABGameInstance* GI = GetGI();
	UBorder* Panel = PABUI::Panel(T, PABUI::Parchment, 28.f, 26.f);
	UHorizontalBox* Columns = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Panel->SetContent(Columns);

	// Left: you + host
	UVerticalBox* L = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	L->AddChildToVerticalBox(PABUI::Text(T, TEXT("Your wizard name"), 18, PABUI::Gold));
	NameBox = PABUI::TextField(T, GI ? GI->PlayerName : TEXT("Wizard"), TEXT("Your name"));
	L->AddChildToVerticalBox(PABUI::Sized(T, NameBox, 320.f))->SetPadding(FMargin(0, 6, 0, 22));
	L->AddChildToVerticalBox(PABUI::Text(T, TEXT("Start your own arena"), 18, PABUI::Gold));
	L->AddChildToVerticalBox(PABUI::Text(T, TEXT("Opens a lobby on your network."), 14, PABUI::InkSoft))->SetPadding(FMargin(0, 2, 0, 6));
	L->AddChildToVerticalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Host a game"), 26, PABUI::ButtonGreen, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->HostGame(); }
	}), 320.f, 66.f));
	L->AddChildToVerticalBox(PABUI::Spacer(T, 26.f));
	L->AddChildToVerticalBox(PABUI::Text(T, TEXT("Join by IP address"), 18, PABUI::Gold));
	UHorizontalBox* IPRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddressBox = PABUI::TextField(T, FString(), TEXT("192.168.0.42"));
	IPRow->AddChildToHorizontalBox(PABUI::Sized(T, AddressBox, 210.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* JoinSlot = IPRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Join"), 18, PABUI::ButtonBlue, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->JoinByAddress(AddressBox->GetText().ToString().TrimStartAndEnd()); }
	}), 100.f));
	JoinSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	L->AddChildToVerticalBox(IPRow)->SetPadding(FMargin(0, 6));
	L->AddChildToVerticalBox(PABUI::Spacer(T, 20.f));
	L->AddChildToVerticalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Back"), 20, PABUI::WaxRed, [this]()
	{
		CommitName();
		ShowPage(PageMain);
	}), 200.f));
	Columns->AddChildToHorizontalBox(L)->SetPadding(FMargin(0.f, 0.f, 30.f, 0.f));

	// Right: LAN browser
	UVerticalBox* R = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* Head = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Head->AddChildToHorizontalBox(PABUI::Sized(T, PABUI::Text(T, TEXT("Games on your network"), 18, PABUI::Gold), 290.f))->SetVerticalAlignment(VAlign_Center);
	RefreshButton = UPABButton::Make(T, TEXT("Refresh"), 16, PABUI::ButtonPurple, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->RefreshServers(); }
	});
	Head->AddChildToHorizontalBox(PABUI::Sized(T, RefreshButton, 130.f));
	R->AddChildToVerticalBox(Head);

	UBorder* ListBack = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	ListBack->SetBrush(PABUI::RoundedBrush(FLinearColor(0.02f, 0.015f, 0.08f, 0.8f), 14.f));
	ListBack->SetPadding(FMargin(8.f));
	UScrollBox* Scroll = T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	ServerList = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(ServerList);
	ListBack->SetContent(Scroll);
	R->AddChildToVerticalBox(PABUI::Sized(T, ListBack, 440.f, 330.f))->SetPadding(FMargin(0, 8));

	StatusText = PABUI::Text(T, GI ? GI->StatusText : FString(), 14, PABUI::InkSoft);
	StatusText->SetAutoWrapText(true);
	R->AddChildToVerticalBox(PABUI::Sized(T, StatusText, 440.f));
	Columns->AddChildToHorizontalBox(R);
	return Panel;
}

void UPABMainMenuWidget::ShowPage(int32 Page)
{
	Pages->SetActiveWidgetIndex(Page);
	if (Page == PagePlay)
	{
		if (UPABGameInstance* G = GetGI())
		{
			G->RefreshServers();
		}
	}
	else if (Page == PageOptions && Options)
	{
		Options->Refresh();
	}
}

void UPABMainMenuWidget::RebuildServerList()
{
	UPABGameInstance* GI = GetGI();
	if (!ServerList || !GI)
	{
		return;
	}
	StatusText->SetText(FText::FromString(GI->StatusText));
	RefreshButton->SetIsEnabled(!GI->bSearching);
	ServerList->ClearChildren();
	if (GI->FoundServers.Num() == 0)
	{
		ServerList->AddChildToVerticalBox(PABUI::Text(WidgetTree, GI->bSearching ? TEXT("Looking for wizards...") : TEXT("No games yet. Host one, or press Refresh."), 16, PABUI::InkSoft))
			->SetPadding(FMargin(8.f));
	}
	for (int32 i = 0; i < GI->FoundServers.Num(); ++i)
	{
		const FPABServerEntry& E = GI->FoundServers[i];
		const FString Caption = FString::Printf(TEXT("%s's arena    %d/%d    %d ms"), *E.HostName, E.Players, E.MaxPlayers, E.Ping);
		UPABButton* Button = UPABButton::Make(WidgetTree, Caption, 17, PABUI::ButtonBlue, [this, i]()
		{
			CommitName();
			if (UPABGameInstance* G = GetGI()) { G->JoinServer(i); }
		});
		ServerList->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 3.f));
	}
}
