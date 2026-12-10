// Copyright Punch A Bunch.
#include "UI/PABMainMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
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

	// Left column (Artboard/styles_menu_01): gold title over a ribbon, then the main buttons.
	UVerticalBox* Column = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UVerticalBox* TitleBox = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* TitleTop = PABUI::Title(T, TEXT("Punch A"), 90);
	UTextBlock* TitleBottom = PABUI::Title(T, TEXT("Bunch"), 106);
	TitleBox->AddChildToVerticalBox(TitleTop)->SetHorizontalAlignment(HAlign_Center);
	{
		// Alegreya's line height is generous: tuck the second line and the ribbon up.
		UVerticalBoxSlot* S = TitleBox->AddChildToVerticalBox(TitleBottom);
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetPadding(FMargin(0.f, -54.f, 0.f, 0.f));
		UVerticalBoxSlot* R = TitleBox->AddChildToVerticalBox(PABUI::Ribbon(T, TEXT("The Broomstick Brawl"), 30));
		R->SetHorizontalAlignment(HAlign_Center);
		R->SetPadding(FMargin(0.f, -30.f, 0.f, 0.f));
	}
	{
		// A few twinkles around the title.
		UOverlay* TitleOverlay = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		TitleOverlay->AddChildToOverlay(TitleBox);
		const struct { EHorizontalAlignment H; EVerticalAlignment V; FMargin Pad; float Size; } Twinkles[] = {
			{ HAlign_Left, VAlign_Top, FMargin(4.f, 18.f, 0.f, 0.f), 40.f },
			{ HAlign_Right, VAlign_Top, FMargin(0.f, 0.f, 12.f, 0.f), 52.f },
			{ HAlign_Right, VAlign_Center, FMargin(0.f, 0.f, 0.f, 10.f), 30.f },
			{ HAlign_Left, VAlign_Bottom, FMargin(30.f, 0.f, 0.f, 70.f), 26.f },
		};
		for (const auto& Tw : Twinkles)
		{
			UOverlaySlot* S = TitleOverlay->AddChildToOverlay(PABUI::Icon(T, TEXT("T_UI_Sparkle"), Tw.Size));
			S->SetHorizontalAlignment(Tw.H);
			S->SetVerticalAlignment(Tw.V);
			S->SetPadding(Tw.Pad);
		}
		TitleBlock = TitleOverlay;
	}
	Column->AddChildToVerticalBox(TitleBlock)->SetHorizontalAlignment(HAlign_Center);
	Column->AddChildToVerticalBox(PABUI::Spacer(T, 22.f));
	Column->AddChildToVerticalBox(BuildMainPage())->SetHorizontalAlignment(HAlign_Center);
	MainColumn = Column;
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Column);
		S->SetAnchors(FAnchors(0.3f, 0.43f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetAutoSize(true);
	}

	// Centered pages (Play, Options): each with a title plaque.
	Pages = T->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	Pages->AddChild(PABUI::Spacer(T, 1.f)); // PageMain lives in the left column
	Pages->AddChild(BuildPlayPage());
	Options = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	Options->OnBack = [this]() { ShowPage(PageMain); };
	Pages->AddChild(Options);
	CenterPages = Pages;
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Pages);
		S->SetAnchors(FAnchors(0.5f, 0.5f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetAutoSize(true);
	}

	// Bottom-left tag with the controls.
	UWidget* Help = PABUI::Chip(T, TEXT("T_UI_IconStar"),
		TEXT("Mouse to steer  -  hold W to fly  -  Space: Spark Burst  -  LMB / RMB: gadget"), 17);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Help);
		S->SetAnchors(FAnchors(0.f, 1.f));
		S->SetAlignment(FVector2D(0.f, 1.f));
		S->SetPosition(FVector2D(24.f, -20.f));
		S->SetAutoSize(true);
	}

	// Info dialog on top of everything.
	DialogLayer = BuildDialog();
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(DialogLayer);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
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
	UpdateDialog();
}

UWidget* UPABMainMenuWidget::BuildDialog()
{
	UWidgetTree* T = WidgetTree;
	// Full-screen dim that swallows clicks to the menu below.
	UBorder* Dim = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.02f, 0.6f));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);

	UBorder* Panel = PABUI::Panel(T, 34.f);
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	DialogTitleText = PABUI::Heading(T, FString(), 28);
	V->AddChildToVerticalBox(DialogTitleText)->SetHorizontalAlignment(HAlign_Center);
	DialogBodyText = PABUI::Text(T, FString(), 18);
	DialogBodyText->SetAutoWrapText(true);
	V->AddChildToVerticalBox(PABUI::Sized(T, DialogBodyText, 520.f))->SetPadding(FMargin(0.f, 14.f, 0.f, 18.f));
	V->AddChildToVerticalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("OK"), 22, EPABButton::Primary, [this]()
	{
		if (UPABGameInstance* G = GetGI()) { G->CloseInfoDialog(); }
	}), 220.f, 82.f))->SetHorizontalAlignment(HAlign_Center);
	Panel->SetContent(V);
	Dim->SetContent(Panel);
	return Dim;
}

void UPABMainMenuWidget::UpdateDialog()
{
	const UPABGameInstance* GI = GetGI();
	const bool bShow = GI && !GI->DialogMessage.IsEmpty();
	if (!DialogLayer)
	{
		return;
	}
	DialogLayer->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		DialogTitleText->SetText(FText::FromString(GI->DialogTitle));
		DialogBodyText->SetText(FText::FromString(GI->DialogMessage));
	}
}

UWidget* UPABMainMenuWidget::BuildMainPage()
{
	UWidgetTree* T = WidgetTree;
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	V->AddChildToVerticalBox(PABUI::Sized(T, PABUI::Sparkled(T,
		UPABButton::Make(T, TEXT("Play"), 32, EPABButton::Primary, [this]() { ShowPage(PagePlay); }, TEXT("T_UI_IconPlay")), 50.f),
		556.f, 133.f))->SetHorizontalAlignment(HAlign_Center);
	auto Add = [T, V](UPABButton* B)
	{
		V->AddChildToVerticalBox(PABUI::Sized(T, B, 388.f, 95.f))->SetHorizontalAlignment(HAlign_Center);
	};
	Add(UPABButton::Make(T, TEXT("Settings"), 24, EPABButton::Secondary, [this]() { ShowPage(PageOptions); }, TEXT("T_UI_IconGear")));
	Add(UPABButton::Make(T, TEXT("Quit"), 24, EPABButton::Secondary, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}, TEXT("T_UI_IconDoor")));
	return V;
}

UWidget* UPABMainMenuWidget::BuildPlayPage()
{
	UWidgetTree* T = WidgetTree;
	UPABGameInstance* GI = GetGI();
	UVerticalBox* Page = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Page->AddChildToVerticalBox(PABUI::Plaque(T, TEXT("Find a Game"), 42, nullptr, 520.f))->SetHorizontalAlignment(HAlign_Center);
	UBorder* Panel = PABUI::Panel(T, 34.f);
	Page->AddChildToVerticalBox(Panel)->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	UHorizontalBox* Columns = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Panel->SetContent(Columns);

	// Left: you + host
	UVerticalBox* L = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	L->AddChildToVerticalBox(PABUI::Heading(T, TEXT("Your wizard name"), 20));
	NameBox = PABUI::TextField(T, GI ? GI->PlayerName : TEXT("Wizard"), TEXT("Your name"));
	L->AddChildToVerticalBox(PABUI::Sized(T, NameBox, 340.f))->SetPadding(FMargin(0, 6, 0, 22));
	L->AddChildToVerticalBox(PABUI::Heading(T, TEXT("Start your own arena"), 20));
	L->AddChildToVerticalBox(PABUI::Text(T, TEXT("Opens a lobby on your network."), 16, PABUI::InkSoft))->SetPadding(FMargin(0, 2, 0, 6));
	L->AddChildToVerticalBox(PABUI::Sized(T, PABUI::Sparkled(T, UPABButton::Make(T, TEXT("Host a game"), 22, EPABButton::Primary, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->HostGame(); }
	}, TEXT("T_UI_IconPlay")), 40.f), 400.f, 100.f));
	L->AddChildToVerticalBox(PABUI::Spacer(T, 22.f));
	L->AddChildToVerticalBox(PABUI::Heading(T, TEXT("Join by IP address"), 20));
	UHorizontalBox* IPRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddressBox = PABUI::TextField(T, FString(), TEXT("192.168.0.42"));
	IPRow->AddChildToHorizontalBox(PABUI::Sized(T, AddressBox, 210.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* JoinSlot = IPRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Join"), 20, EPABButton::Secondary, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->JoinByAddress(AddressBox->GetText().ToString().TrimStartAndEnd()); }
	}), 150.f, 80.f));
	JoinSlot->SetPadding(FMargin(6.f, 0.f, 0.f, 0.f));
	JoinSlot->SetVerticalAlignment(VAlign_Center);
	L->AddChildToVerticalBox(IPRow)->SetPadding(FMargin(0, 6));
	L->AddChildToVerticalBox(PABUI::Spacer(T, 18.f));
	L->AddChildToVerticalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("Back"), 21, EPABButton::Secondary, [this]()
	{
		CommitName();
		ShowPage(PageMain);
	}, TEXT("T_UI_IconBack")), 250.f, 82.f));
	Columns->AddChildToHorizontalBox(L)->SetPadding(FMargin(0.f, 0.f, 34.f, 0.f));

	// Right: LAN browser
	UVerticalBox* R = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UHorizontalBox* Head = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBoxSlot* HeadText = Head->AddChildToHorizontalBox(PABUI::Heading(T, TEXT("Games on your network"), 20));
	HeadText->SetVerticalAlignment(VAlign_Center);
	HeadText->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	RefreshButton = UPABButton::Make(T, TEXT("Refresh"), 19, EPABButton::Secondary, [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->RefreshServers(); }
	});
	Head->AddChildToHorizontalBox(PABUI::Sized(T, RefreshButton, 190.f, 78.f))->SetVerticalAlignment(VAlign_Center);
	R->AddChildToVerticalBox(Head);

	UBorder* ListBack = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	ListBack->SetBrush(PABUI::TexBrush(TEXT("T_UI_TextField"), FVector2D(128.f, 36.f), FMargin(0.1f, 0.3f)));
	ListBack->SetPadding(FMargin(10.f));
	UScrollBox* Scroll = T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	ServerList = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(ServerList);
	ListBack->SetContent(Scroll);
	R->AddChildToVerticalBox(PABUI::Sized(T, ListBack, 480.f, 340.f))->SetPadding(FMargin(0, 8));

	StatusText = PABUI::Text(T, GI ? GI->StatusText : FString(), 16, PABUI::InkSoft);
	StatusText->SetAutoWrapText(true);
	R->AddChildToVerticalBox(PABUI::Sized(T, StatusText, 480.f));
	Columns->AddChildToHorizontalBox(R);
	return Page;
}

void UPABMainMenuWidget::ShowPage(int32 Page)
{
	Pages->SetActiveWidgetIndex(Page);
	MainColumn->SetVisibility(Page == PageMain ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	CenterPages->SetVisibility(Page == PageMain ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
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
	UpdateDialog();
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
		ServerList->AddChildToVerticalBox(PABUI::Text(WidgetTree, GI->bSearching ? TEXT("Looking for wizards...") : TEXT("No games yet. Host one, or press Refresh."), 18, PABUI::InkSoft))
			->SetPadding(FMargin(8.f));
	}
	for (int32 i = 0; i < GI->FoundServers.Num(); ++i)
	{
		const FPABServerEntry& E = GI->FoundServers[i];
		FString Caption = FString::Printf(TEXT("%s's arena    %d/%d    %d ms"), *E.HostName, E.Players, E.MaxPlayers, E.Ping);
		if (E.Version != UPABGameInstance::GetGameVersion())
		{
			Caption += FString::Printf(TEXT("    v%s"), E.Version.IsEmpty() ? TEXT("?") : *E.Version);
		}
		UPABButton* Button = UPABButton::Make(WidgetTree, Caption, 18, EPABButton::Secondary, [this, i]()
		{
			CommitName();
			if (UPABGameInstance* G = GetGI()) { G->JoinServer(i); }
		});
		ServerList->AddChildToVerticalBox(PABUI::Sized(WidgetTree, Button, 0.f, 78.f))->SetPadding(FMargin(0.f, 0.f));
	}
}
