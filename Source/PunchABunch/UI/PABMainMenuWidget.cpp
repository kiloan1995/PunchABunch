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
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PABGameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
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
	UPABGameInstance* GI = GetGI();

	// Title
	UVerticalBox* TitleBox = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* Title = PABUI::Text(T, TEXT("Punch A Bunch"), 84, PABUI::Gold, true);
	UTextBlock* Subtitle = PABUI::Text(T, TEXT("~ The Broomstick Brawl ~"), 28, FLinearColor::White, true);
	TitleBox->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);
	TitleBox->AddChildToVerticalBox(Subtitle)->SetHorizontalAlignment(HAlign_Center);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(TitleBox);
		S->SetAnchors(FAnchors(0.5f, 0.f));
		S->SetAlignment(FVector2D(0.5f, 0.f));
		S->SetPosition(FVector2D(0.f, 40.f));
		S->SetAutoSize(true);
	}

	// Parchment panel
	UBorder* Panel = PABUI::Panel(T, PABUI::Parchment, 28.f, 26.f);
	UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(V);

	auto AddRow = [V](UWidget* W, float Top = 6.f)
	{
		UVerticalBoxSlot* S = V->AddChildToVerticalBox(W);
		S->SetPadding(FMargin(0.f, Top, 0.f, 0.f));
		return S;
	};
	auto SizedW = [T](UWidget* W, float Width)
	{
		USizeBox* Box = T->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(Width);
		Box->SetContent(W);
		return Box;
	};

	AddRow(PABUI::Text(T, TEXT("Your wizard name"), 16, PABUI::Ink), 0.f);
	NameBox = T->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	NameBox->SetText(FText::FromString(GI ? GI->PlayerName : TEXT("Wizard")));
	AddRow(SizedW(NameBox, 420.f));

	AddRow(UPABButton::Make(T, TEXT("Host a LAN game"), 22, FLinearColor(0.15f, 0.55f, 0.25f), [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->HostGame(); }
	}), 16.f);

	AddRow(UPABButton::Make(T, TEXT("Find LAN games"), 22, FLinearColor(0.15f, 0.35f, 0.75f), [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->RefreshServers(); }
	}), 10.f);

	UScrollBox* Scroll = T->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	ServerList = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(ServerList);
	USizeBox* ScrollSize = T->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ScrollSize->SetHeightOverride(150.f);
	ScrollSize->SetWidthOverride(420.f);
	ScrollSize->SetContent(Scroll);
	AddRow(ScrollSize, 6.f);

	AddRow(PABUI::Text(T, TEXT("Or join by IP address"), 16, PABUI::Ink), 8.f);
	UHorizontalBox* IPRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	AddressBox = T->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	AddressBox->SetHintText(FText::FromString(TEXT("192.168.0.42")));
	IPRow->AddChildToHorizontalBox(SizedW(AddressBox, 290.f))->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* JoinSlot = IPRow->AddChildToHorizontalBox(UPABButton::Make(T, TEXT("Join"), 18, FLinearColor(0.15f, 0.35f, 0.75f), [this]()
	{
		CommitName();
		if (UPABGameInstance* G = GetGI()) { G->JoinByAddress(AddressBox->GetText().ToString().TrimStartAndEnd()); }
	}));
	JoinSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	AddRow(IPRow);

	AddRow(UPABButton::Make(T, TEXT("Quit"), 18, PABUI::WaxRed, [this]()
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
	}), 16.f);

	StatusText = PABUI::Text(T, GI ? GI->StatusText : FString(), 14, PABUI::WaxRed);
	StatusText->SetAutoWrapText(true);
	AddRow(SizedW(StatusText, 420.f), 10.f);

	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Panel);
		S->SetAnchors(FAnchors(0.5f, 0.58f));
		S->SetAlignment(FVector2D(0.5f, 0.5f));
		S->SetAutoSize(true);
	}

	UTextBlock* Help = PABUI::Text(T,
		TEXT("Steer with the mouse  -  W / S speed up & slow down  -  Space: Spark Burst  -  LMB / RMB: gadget  -  Stay over the arena!"),
		14, FLinearColor::White, true);
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Help);
		S->SetAnchors(FAnchors(0.5f, 1.f));
		S->SetAlignment(FVector2D(0.5f, 1.f));
		S->SetPosition(FVector2D(0.f, -16.f));
		S->SetAutoSize(true);
	}

	if (GI)
	{
		ListHandle = GI->OnServerListChanged.AddUObject(this, &UPABMainMenuWidget::RebuildServerList);
	}
	RebuildServerList();
}

void UPABMainMenuWidget::RebuildServerList()
{
	UPABGameInstance* GI = GetGI();
	if (!ServerList || !GI)
	{
		return;
	}
	StatusText->SetText(FText::FromString(GI->StatusText));
	ServerList->ClearChildren();
	for (int32 i = 0; i < GI->FoundServers.Num(); ++i)
	{
		const FPABServerEntry& E = GI->FoundServers[i];
		const FString Caption = FString::Printf(TEXT("%s's arena   (%d/%d)   %d ms"), *E.HostName, E.Players, E.MaxPlayers, E.Ping);
		UPABButton* Button = UPABButton::Make(WidgetTree, Caption, 16, FLinearColor(0.55f, 0.3f, 0.75f), [this, i]()
		{
			CommitName();
			if (UPABGameInstance* G = GetGI()) { G->JoinServer(i); }
		});
		ServerList->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 2.f));
	}
}
