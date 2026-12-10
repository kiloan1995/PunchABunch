// Copyright Punch A Bunch.
#include "UI/PABLobbyWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PABLobby.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "FX/PABAudio.h"
#include "UI/PABOptionsWidget.h"

namespace
{
	const TCHAR* Tips[] = {
		TEXT("Tip: lure rivals into the brambles - three pricks and they pop!"),
		TEXT("Tip: the lowered lance is fast but turns like a stubborn cauldron."),
		TEXT("Tip: Spark Burst (Space) can save you from falling off the edge."),
		TEXT("Tip: pull with the Lodestone, then push - straight into a toadstool."),
		TEXT("Tip: the orb above a portal shows the color of where it sends you."),
		TEXT("Tip: holes in the Clocktower roof count as off the arena - mind your step!"),
		TEXT("Tip: a burning barrel blows up after a few seconds - punch it toward your rivals!"),
		TEXT("Tip: every place counts - outlasting just one more wizard still earns points."),
	};

	UCanvasPanelSlot* PlaceInLobby(UCanvasPanel* Canvas, UWidget* W, FAnchors Anchors, FVector2D Alignment, FVector2D Pos)
	{
		UCanvasPanelSlot* S = Canvas->AddChildToCanvas(W);
		S->SetAnchors(Anchors);
		S->SetAlignment(Alignment);
		S->SetPosition(Pos);
		S->SetAutoSize(true);
		return S;
	}

	TArray<FString> NumberOptions(int32 From, int32 To)
	{
		TArray<FString> Out;
		for (int32 i = From; i <= To; ++i)
		{
			Out.Add(FString::FromInt(i));
		}
		return Out;
	}
}

APABLobbyPlayerController* UPABLobbyWidget::GetPC() const
{
	return GetOwningPlayer<APABLobbyPlayerController>();
}

bool UPABLobbyWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Build();
	}
	return bResult;
}

void UPABLobbyWidget::Build()
{
	// Layout from Artboard/styles_menu_03 (Lobby): back button + plaque top-left, menu buttons on the left,
	// arena card and the wizard list on the right, lobby address bottom-left. The 3D lobby shows in the middle.
	UWidgetTree* T = WidgetTree;
	UCanvasPanel* Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	T->RootWidget = Root;
	UCanvasPanel* Main = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	MainLayer = Main;
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(Main);
		S->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		S->SetOffsets(FMargin(0.f));
	}

	// ---------------- Header: back + plaque ----------------
	UHorizontalBox* Header = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBoxSlot* BackSlot = Header->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeIcon(T, TEXT("T_UI_IconBack"), [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->LeaveLobby(); }
	}), 80.f, 80.f));
	BackSlot->SetVerticalAlignment(VAlign_Center);
	BackSlot->SetPadding(FMargin(0.f, 10.f, 18.f, 0.f));
	Header->AddChildToHorizontalBox(PABUI::Plaque(T, TEXT("Lobby"), 46, nullptr, 400.f, 1.25f));
	PlaceInLobby(Main, Header, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(32.f, 16.f));

	// ---------------- Left: menu buttons + your wizard ----------------
	UVerticalBox* Left = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ReadyButton = UPABButton::Make(T, TEXT("I'm ready!"), 22, EPABButton::Primary, [this]()
	{
		APABLobbyPlayerController* PC = GetPC();
		const APABPlayerState* PS = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
		if (PC && PS)
		{
			PC->ServerSetReady(!PS->bReady);
			PABAudio::Play(this, EPABSfx::Ready);
		}
	}, TEXT("T_UI_IconCheck"));
	StartButton = UPABButton::Make(T, TEXT("Start Game"), 22, EPABButton::Primary, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerStartMatch(); }
	}, TEXT("T_UI_IconPlay"));
	// Artboard: primary face 287 x 80, secondaries 276 x 60 at an 80-unit pitch.
	ReadyWrap = PABUI::Sized(T, PABUI::Sparkled(T, ReadyButton, 44.f), 386.f, 104.f);
	StartWrap = PABUI::Sized(T, PABUI::Sparkled(T, StartButton, 44.f), 386.f, 104.f);
	Left->AddChildToVerticalBox(ReadyWrap);
	Left->AddChildToVerticalBox(StartWrap);
	auto AddLeft = [T, Left](UPABButton* B)
	{
		UVerticalBoxSlot* S = Left->AddChildToVerticalBox(PABUI::Sized(T, B, 308.f, 84.f));
		S->SetHorizontalAlignment(HAlign_Left);
		S->SetPadding(FMargin(28.f, 0.f, 0.f, 0.f));
	};
	AddLeft(UPABButton::Make(T, TEXT("Settings"), 20, EPABButton::Secondary, [this]() { ShowOptions(true); }, TEXT("T_UI_IconGear")));
	AddLeft(UPABButton::Make(T, TEXT("Leave Lobby"), 20, EPABButton::Secondary, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->LeaveLobby(); }
	}, TEXT("T_UI_IconDoor")));

	UBorder* YouPanel = PABUI::Panel(T, 26.f);
	UVerticalBox* YV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	YouPanel->SetContent(YV);
	YV->AddChildToVerticalBox(PABUI::Heading(T, TEXT("Your house color"), 19))->SetPadding(FMargin(0, 0, 0, 8));
	UHorizontalBox* ColorRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeArrow(T, -1, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(-1); }
	}), 40.f, 40.f))->SetVerticalAlignment(VAlign_Center);
	ColorSwatch = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	ColorSwatch->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 12.f, PABUI::Ink, 2.f));
	ColorSwatch->SetPadding(FMargin(6.f, 4.f));
	ColorSwatch->SetHorizontalAlignment(HAlign_Center);
	ColorSwatch->SetVerticalAlignment(VAlign_Center);
	ColorName = PABUI::Text(T, TEXT(""), 17, FLinearColor::White, true);
	ColorName->SetJustification(ETextJustify::Center);
	ColorSwatch->SetContent(ColorName);
	UHorizontalBoxSlot* SwatchSlot = ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, ColorSwatch, 180.f, 36.f));
	SwatchSlot->SetPadding(FMargin(6.f, 0.f));
	SwatchSlot->SetVerticalAlignment(VAlign_Center);
	ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::MakeArrow(T, 1, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(1); }
	}), 40.f, 40.f))->SetVerticalAlignment(VAlign_Center);
	YV->AddChildToVerticalBox(ColorRow);
	Left->AddChildToVerticalBox(YouPanel)->SetPadding(FMargin(22.f, 14.f, 0.f, 0.f));
	PlaceInLobby(Main, Left, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(14.f, 172.f));

	// ---------------- Right: arena card ----------------
	UVerticalBox* Right = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UBorder* Card = PABUI::Panel(T, 26.f);
	UVerticalBox* CV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(CV);
	ArenaTitle = PABUI::Heading(T, TEXT("Random order"), 22);
	CV->AddChildToVerticalBox(ArenaTitle)->SetHorizontalAlignment(HAlign_Center);
	UBorder* Rules = PABUI::InsetPanel(T, 12.f);
	UVerticalBox* RV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Rules->SetContent(RV);
	CV->AddChildToVerticalBox(Rules)->SetPadding(FMargin(0, 10, 0, 10));

	auto AddRule = [this, T, RV](const FString& Label, TSharedPtr<FPABSelector>& Out, const TArray<FString>& Options, EPABLobbySetting Setting)
	{
		Out = FPABSelector::Make(T, Options, 0, 170.f, nullptr, 34.f, 16);
		Out->OnStep = [this, Setting](int32 Dir)
		{
			if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(Setting, Dir); }
		};
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UHorizontalBoxSlot* LS = H->AddChildToHorizontalBox(PABUI::Text(T, Label, 17, PABUI::Ink, true));
		LS->SetVerticalAlignment(VAlign_Center);
		LS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		H->AddChildToHorizontalBox(Out->Root)->SetVerticalAlignment(VAlign_Center);
		RV->AddChildToVerticalBox(H)->SetPadding(FMargin(0, 3));
	};
	TArray<FString> SpeedOptions;
	for (const float Speed : PAB::GetSpeedOptions())
	{
		SpeedOptions.Add(PAB::GetSpeedName(Speed));
	}
	TArray<FString> ArenaOptions = { TEXT("Random order") };
	for (const FPABArenaInfo& Arena : PAB::GetArenas())
	{
		ArenaOptions.Add(Arena.Name);
	}
	AddRule(TEXT("Arena"), ArenaSel, ArenaOptions, EPABLobbySetting::Arena);
	AddRule(TEXT("Lives per round"), LivesSel, NumberOptions(1, 5), EPABLobbySetting::Lives);
	AddRule(TEXT("Broom speed"), SpeedSel, SpeedOptions, EPABLobbySetting::Speed);

	auto InfoLine = [T, CV](const TCHAR* IconTex, const FString& Caption) -> UTextBlock*
	{
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Icon(T, IconTex, 26.f))->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Txt = PABUI::Text(T, Caption, 16, PABUI::Ink, true);
		UHorizontalBoxSlot* TS = H->AddChildToHorizontalBox(Txt);
		TS->SetVerticalAlignment(VAlign_Center);
		TS->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
		CV->AddChildToVerticalBox(H)->SetPadding(FMargin(4, 3));
		return Txt;
	};
	PlayersInfo = InfoLine(TEXT("T_UI_IconPeople"), TEXT("Players: 1"));
	FString PointsList;
	for (const int32 Points : UPABTuning::Get()->PlacementPoints)
	{
		PointsList += PointsList.IsEmpty() ? FString::FromInt(Points) : FString::Printf(TEXT("-%d"), Points);
	}
	InfoLine(TEXT("T_UI_IconStar"), FString::Printf(TEXT("Mode: Last Man Standing, %d rounds"), FMath::Max(1, UPABTuning::Get()->TournamentRounds)));
	CV->AddChildToVerticalBox(PABUI::Text(T, FString::Printf(TEXT("Points per place: %s.  Gadgets rotate: Lodestone Charm, Bonk Glove, Unicorn Lance."), *PointsList), 14, PABUI::InkSoft))
		->SetPadding(FMargin(4, 6, 4, 0));
	RulesHint = PABUI::Text(T, TEXT(""), 14, PABUI::Gold);
	CV->AddChildToVerticalBox(RulesHint)->SetPadding(FMargin(4, 4, 4, 0));
	for (UWidget* W : CV->GetAllChildren())
	{
		if (UTextBlock* Txt = Cast<UTextBlock>(W); Txt && Txt != ArenaTitle) { Txt->SetAutoWrapText(true); }
	}
	Right->AddChildToVerticalBox(PABUI::Sized(T, Card, 500.f));

	// ---------------- Right: wizards ----------------
	UBorder* PlayersPanel = PABUI::Panel(T, 24.f);
	UVerticalBox* PV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PlayersPanel->SetContent(PV);
	PlayersHeading = PABUI::Heading(T, TEXT("Wizards"), 22);
	PV->AddChildToVerticalBox(PlayersHeading)->SetPadding(FMargin(4, 0, 0, 6));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		FRow& Row = Rows[i];
		Row.Root = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Root->SetBrush(PABUI::RowBrush(false));
		Row.Root->SetPadding(FMargin(14.f, 4.f));
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row.Swatch = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Swatch->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 11.f, PABUI::Ink, 2.f));
		H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Swatch, 18.f, 18.f))->SetVerticalAlignment(VAlign_Center);
		Row.Name = PABUI::Text(T, TEXT(""), 18, PABUI::Ink, true);
		UHorizontalBoxSlot* NameSlot = H->AddChildToHorizontalBox(Row.Name);
		NameSlot->SetPadding(FMargin(12.f, 0.f));
		NameSlot->SetVerticalAlignment(VAlign_Center);
		NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Row.Tag = PABUI::Text(T, TEXT(""), 15, PABUI::InkSoft, true);
		H->AddChildToHorizontalBox(Row.Tag)->SetVerticalAlignment(VAlign_Center);
		Row.Root->SetContent(H);
		PV->AddChildToVerticalBox(PABUI::Sized(T, Row.Root, 0.f, 40.f))->SetPadding(FMargin(0, 2));
		Row.Root->SetVisibility(ESlateVisibility::Collapsed);
	}
	Right->AddChildToVerticalBox(PABUI::Sized(T, PlayersPanel, 500.f))->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	PlaceInLobby(Main, Right, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-32.f, 36.f));

	// ---------------- Bottom-left: lobby address ----------------
	UBorder* AddressPanel = PABUI::Panel(T, 22.f);
	UVerticalBox* AV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	AddressPanel->SetContent(AV);
	AV->AddChildToVerticalBox(PABUI::Text(T, TEXT("Lobby address"), 16, PABUI::InkSoft, true));
	AddressText = PABUI::Text(T, TEXT("-"), 24, PABUI::Ink, true);
	AddressText->SetFont(PABUI::Font(24, FName(TEXT("Bold"))));
	AV->AddChildToVerticalBox(AddressText);
	HostLine = PABUI::Text(T, TEXT(""), 14, PABUI::InkSoft);
	HostLine->SetAutoWrapText(true);
	AV->AddChildToVerticalBox(HostLine);
	PlaceInLobby(Main, PABUI::Sized(T, AddressPanel, 330.f), FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(32.f, -28.f));

	// ---------------- Bottom-centre: rotating tips ----------------
	UTextBlock* TipText = nullptr;
	UWidget* TipChip = PABUI::Chip(T, TEXT("T_UI_IconStar"), Tips[0], 17, &TipText);
	Tip = TipText;
	PlaceInLobby(Main, TipChip, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -16.f));

	// ---------------- Settings overlay ----------------
	Options = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	Options->OnBack = [this]() { ShowOptions(false); };
	PlaceInLobby(Root, Options, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	ShowOptions(false);
}

void UPABLobbyWidget::ShowOptions(bool bShow)
{
	MainLayer->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	Options->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bShow)
	{
		Options->Refresh();
	}
}

void UPABLobbyWidget::UpdateLobby()
{
	const APABLobbyGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABLobbyGameState>() : nullptr;
	APABLobbyPlayerController* PC = GetPC();
	const APABPlayerState* Me = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
	if (!GS || !Me)
	{
		return;
	}
	const bool bHost = Me->bIsHost;

	// Players
	TArray<const APABPlayerState*> Players;
	const APABPlayerState* Host = nullptr;
	int32 Waiting = 0;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (const APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			Players.Add(P);
			if (P->bIsHost) { Host = P; }
			else if (!P->bReady) { Waiting++; }
		}
	}
	PlayersHeading->SetText(FText::FromString(FString::Printf(TEXT("Wizards  (%d / 8)"), Players.Num())));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		FRow& Row = Rows[i];
		if (!Players.IsValidIndex(i))
		{
			Row.Root->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const APABPlayerState* P = Players[i];
		Row.Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		const FLinearColor House = PAB::GetHouseColor(P->ColorIndex);
		Row.Swatch->SetBrushColor(House);
		Row.Name->SetText(FText::FromString(P->GetPlayerName() + (P == Me ? TEXT("  (you)") : TEXT(""))));
		if (P->bIsHost)
		{
			Row.Tag->SetText(FText::FromString(TEXT("HOST")));
			Row.Tag->SetColorAndOpacity(FSlateColor(PABUI::Gold));
		}
		else
		{
			Row.Tag->SetText(FText::FromString(P->bReady ? TEXT("READY") : TEXT("not ready")));
			Row.Tag->SetColorAndOpacity(FSlateColor(P->bReady ? FLinearColor(0.4f, 1.f, 0.4f) : PABUI::InkSoft));
		}
		Row.Root->SetBrush(PABUI::RowBrush(P == Me));
	}

	AddressText->SetText(FText::FromString(GS->HostAddress.IsEmpty() ? TEXT("Local network") : GS->HostAddress));
	HostLine->SetText(FText::FromString(FString::Printf(TEXT("%s's arena - friends find it under Find a Game."), Host ? *Host->GetPlayerName() : TEXT("?"))));
	PlayersInfo->SetText(FText::FromString(FString::Printf(TEXT("Players: %d / 8"), Players.Num())));

	// Rules (server-driven)
	const FPABMatchSettings& S = GS->Settings;
	LivesSel->SetIndex(FMath::Clamp(S.LivesPerRound - 1, 0, 4), false);
	SpeedSel->SetIndex(PAB::GetSpeedOptionIndex(S.SpeedMultiplier), false);
	ArenaSel->SetIndex(PAB::GetArenas().IsValidIndex(S.ArenaIndex) ? S.ArenaIndex + 1 : 0, false);
	ArenaTitle->SetText(FText::FromString(PAB::GetArenas().IsValidIndex(S.ArenaIndex) ? PAB::GetArenas()[S.ArenaIndex].Name : FString(TEXT("Random Arenas"))));
	for (const TSharedPtr<FPABSelector>& Sel : { LivesSel, SpeedSel, ArenaSel })
	{
		Sel->SetEnabled(bHost && !GS->bStarting);
	}
	RulesHint->SetText(FText::FromString(bHost ? TEXT("You are the host - set the rules for everyone.") : TEXT("Only the host can change the rules.")));

	// Me
	const FLinearColor MyColor = PAB::GetHouseColor(Me->ColorIndex);
	ColorSwatch->SetBrushColor(MyColor);
	ColorName->SetText(FText::FromString(PAB::GetHouseName(Me->ColorIndex)));

	// Buttons
	ReadyWrap->SetVisibility(bHost ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	StartWrap->SetVisibility(bHost ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!bHost && Me->bReady != bLastReady)
	{
		bLastReady = Me->bReady;
		ReadyButton->SetKind(Me->bReady ? EPABButton::Secondary : EPABButton::Primary);
		ReadyButton->SetCaption(Me->bReady ? TEXT("Wait, not ready!") : TEXT("I'm ready!"));
	}
	if (bHost)
	{
		const bool bCanStart = Waiting == 0 && !GS->bStarting;
		StartButton->SetIsEnabled(bCanStart);
		StartButton->SetCaption(GS->bStarting ? TEXT("Flying off...") : (Waiting > 0 ? FString::Printf(TEXT("Waiting for %d wizard%s"), Waiting, Waiting == 1 ? TEXT("") : TEXT("s")) : TEXT("Start Game")));
	}

	// Rotating tips
	TipTimer += GetWorld()->GetDeltaSeconds();
	if (TipTimer > 7.f)
	{
		TipTimer = 0.f;
		TipIndex = (TipIndex + 1) % UE_ARRAY_COUNT(Tips);
		Tip->SetText(FText::FromString(Tips[TipIndex]));
	}
}
