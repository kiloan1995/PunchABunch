// Copyright Punch A Bunch.
#include "UI/PABLobbyWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PABLobby.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "FX/PABAudio.h"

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
	UWidgetTree* T = WidgetTree;
	UCanvasPanel* Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	T->RootWidget = Root;

	// Header
	UVerticalBox* Header = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Header->AddChildToVerticalBox(PABUI::Text(T, TEXT("Wizard Lobby"), 58, PABUI::Gold, true))->SetHorizontalAlignment(HAlign_Center);
	Subtitle = PABUI::Text(T, TEXT(""), 18, PABUI::Ink, true);
	Header->AddChildToVerticalBox(Subtitle)->SetHorizontalAlignment(HAlign_Center);
	PlaceInLobby(Root, Header, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 24.f));

	UHorizontalBox* Columns = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	PlaceInLobby(Root, Columns, FAnchors(0.5f, 0.52f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);

	// ---------------- Players ----------------
	UBorder* PlayersPanel = PABUI::Panel(T, PABUI::Parchment, 24.f, 20.f);
	UVerticalBox* PV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PlayersPanel->SetContent(PV);
	PlayersHeading = PABUI::Text(T, TEXT("Wizards"), 26, PABUI::Gold);
	PV->AddChildToVerticalBox(PlayersHeading)->SetPadding(FMargin(0, 0, 0, 8));
	for (int32 i = 0; i < MaxRows; ++i)
	{
		FRow& Row = Rows[i];
		Row.Root = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Root->SetBrush(PABUI::RoundedBrush(FLinearColor(0.1f, 0.07f, 0.28f, 1.f), 12.f));
		Row.Root->SetPadding(FMargin(10.f, 6.f));
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row.Swatch = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Swatch->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 11.f, PABUI::Ink, 2.f));
		H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Swatch, 22.f, 22.f))->SetVerticalAlignment(VAlign_Center);
		Row.Name = PABUI::Text(T, TEXT(""), 20, PABUI::Ink);
		UHorizontalBoxSlot* NameSlot = H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Name, 230.f));
		NameSlot->SetPadding(FMargin(12.f, 0.f));
		NameSlot->SetVerticalAlignment(VAlign_Center);
		Row.Tag = PABUI::Text(T, TEXT(""), 16, PABUI::InkSoft);
		H->AddChildToHorizontalBox(PABUI::Sized(T, Row.Tag, 120.f))->SetVerticalAlignment(VAlign_Center);
		Row.Root->SetContent(H);
		PV->AddChildToVerticalBox(Row.Root)->SetPadding(FMargin(0, 3));
		Row.Root->SetVisibility(ESlateVisibility::Collapsed);
	}
	Columns->AddChildToHorizontalBox(PABUI::Sized(T, PlayersPanel, 460.f, 520.f))->SetPadding(FMargin(12.f));

	// ---------------- Rules & you ----------------
	UBorder* RulesPanel = PABUI::Panel(T, PABUI::Parchment, 24.f, 20.f);
	UVerticalBox* RV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RulesPanel->SetContent(RV);
	RV->AddChildToVerticalBox(PABUI::Text(T, TEXT("Last Man Standing"), 26, PABUI::Gold))->SetPadding(FMargin(0, 0, 0, 6));

	auto AddRule = [this, T, RV](const FString& Label, TSharedPtr<FPABSelector>& Out, const TArray<FString>& Options, EPABLobbySetting Setting)
	{
		Out = FPABSelector::Make(T, Options, 0, 250.f, nullptr);
		Out->OnStep = [this, Setting](int32 Dir)
		{
			if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerChangeSetting(Setting, Dir); }
		};
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		H->AddChildToHorizontalBox(PABUI::Sized(T, PABUI::Text(T, Label, 18, PABUI::Ink), 170.f))->SetVerticalAlignment(VAlign_Center);
		H->AddChildToHorizontalBox(Out->Root)->SetVerticalAlignment(VAlign_Center);
		RV->AddChildToVerticalBox(H)->SetPadding(FMargin(0, 4));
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
	AddRule(TEXT("Lives per round"), LivesSel, NumberOptions(1, 5), EPABLobbySetting::Lives);
	AddRule(TEXT("Broom speed"), SpeedSel, SpeedOptions, EPABLobbySetting::Speed);
	AddRule(TEXT("Arena"), ArenaSel, ArenaOptions, EPABLobbySetting::Arena);
	RulesHint = PABUI::Text(T, TEXT(""), 14, PABUI::InkSoft);
	RV->AddChildToVerticalBox(RulesHint)->SetPadding(FMargin(0, 4, 0, 0));
	FString PointsList;
	for (const int32 Points : UPABTuning::Get()->PlacementPoints)
	{
		PointsList += PointsList.IsEmpty() ? FString::FromInt(Points) : FString::Printf(TEXT("-%d"), Points);
	}
	RV->AddChildToVerticalBox(PABUI::Text(T, FString::Printf(TEXT("Tournament of %d rounds. Points per place: %s.\nGadgets rotate: Lodestone Charm, Bonk Glove, Unicorn Lance."),
		FMath::Max(1, UPABTuning::Get()->TournamentRounds), *PointsList), 14, PABUI::InkSoft))->SetPadding(FMargin(0, 2, 0, 14));

	RV->AddChildToVerticalBox(PABUI::Text(T, TEXT("Your wizard"), 26, PABUI::Gold))->SetPadding(FMargin(0, 0, 0, 6));
	UHorizontalBox* ColorRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, PABUI::Text(T, TEXT("House color"), 18, PABUI::Ink), 170.f))->SetVerticalAlignment(VAlign_Center);
	ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT("<"), 18, PABUI::ButtonPurple, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(-1); }
	}), 48.f))->SetVerticalAlignment(VAlign_Center);
	ColorSwatch = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	ColorSwatch->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 12.f, PABUI::Ink, 2.f));
	ColorSwatch->SetPadding(FMargin(6.f, 4.f));
	ColorName = PABUI::Text(T, TEXT(""), 18, FLinearColor::White, true);
	ColorName->SetJustification(ETextJustify::Center);
	ColorSwatch->SetContent(ColorName);
	UHorizontalBoxSlot* SwatchSlot = ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, ColorSwatch, 210.f));
	SwatchSlot->SetPadding(FMargin(8.f, 0.f));
	SwatchSlot->SetVerticalAlignment(VAlign_Center);
	ColorRow->AddChildToHorizontalBox(PABUI::Sized(T, UPABButton::Make(T, TEXT(">"), 18, PABUI::ButtonPurple, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerCycleColor(1); }
	}), 48.f))->SetVerticalAlignment(VAlign_Center);
	RV->AddChildToVerticalBox(ColorRow)->SetPadding(FMargin(0, 4));

	Columns->AddChildToHorizontalBox(PABUI::Sized(T, RulesPanel, 560.f, 520.f))->SetPadding(FMargin(12.f));

	// ---------------- Bottom buttons ----------------
	UHorizontalBox* Buttons = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UPABButton* Leave = UPABButton::Make(T, TEXT("Leave"), 22, PABUI::WaxRed, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->LeaveLobby(); }
	});
	ReadyButton = UPABButton::Make(T, TEXT("I'm ready!"), 24, PABUI::ButtonGreen, [this]()
	{
		APABLobbyPlayerController* PC = GetPC();
		const APABPlayerState* PS = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
		if (PC && PS)
		{
			PC->ServerSetReady(!PS->bReady);
			PABAudio::Play(this, EPABSfx::Ready);
		}
	});
	StartButton = UPABButton::Make(T, TEXT("Start the tournament!"), 24, PABUI::ButtonGreen, [this]()
	{
		if (APABLobbyPlayerController* PC = GetPC()) { PC->ServerStartMatch(); }
	});
	Buttons->AddChildToHorizontalBox(PABUI::Sized(T, Leave, 220.f, 60.f))->SetPadding(FMargin(8.f));
	Buttons->AddChildToHorizontalBox(PABUI::Sized(T, ReadyButton, 320.f, 60.f))->SetPadding(FMargin(8.f));
	Buttons->AddChildToHorizontalBox(PABUI::Sized(T, StartButton, 380.f, 60.f))->SetPadding(FMargin(8.f));
	PlaceInLobby(Root, Buttons, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -56.f));

	Tip = PABUI::Text(T, Tips[0], 15, PABUI::Ink, true);
	PlaceInLobby(Root, Tip, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -18.f));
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
		Row.Root->SetBrush(PABUI::RoundedBrush(FLinearColor(0.1f, 0.07f, 0.28f, 1.f), 12.f, P == Me ? PABUI::Gold : FLinearColor(House.R, House.G, House.B, 0.6f), P == Me ? 2.5f : 1.5f));
	}

	Subtitle->SetText(FText::FromString(FString::Printf(TEXT("%s's arena  -  friends can join via Find Games%s"),
		Host ? *Host->GetPlayerName() : TEXT("?"),
		GS->HostAddress.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" or IP %s"), *GS->HostAddress))));

	// Rules (server-driven)
	const FPABMatchSettings& S = GS->Settings;
	LivesSel->SetIndex(FMath::Clamp(S.LivesPerRound - 1, 0, 4), false);
	SpeedSel->SetIndex(PAB::GetSpeedOptionIndex(S.SpeedMultiplier), false);
	ArenaSel->SetIndex(PAB::GetArenas().IsValidIndex(S.ArenaIndex) ? S.ArenaIndex + 1 : 0, false);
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
	ReadyButton->SetVisibility(bHost ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	StartButton->SetVisibility(bHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bHost && Me->bReady != bLastReady)
	{
		bLastReady = Me->bReady;
		ReadyButton->SetStyle(PABUI::ButtonStyle(Me->bReady ? PABUI::ButtonPurple : PABUI::ButtonGreen));
		ReadyButton->SetCaption(Me->bReady ? TEXT("Wait, not ready!") : TEXT("I'm ready!"));
	}
	if (bHost)
	{
		const bool bCanStart = Waiting == 0 && !GS->bStarting;
		StartButton->SetIsEnabled(bCanStart);
		StartButton->SetCaption(GS->bStarting ? TEXT("Flying off...") : (Waiting > 0 ? FString::Printf(TEXT("Waiting for %d wizard%s"), Waiting, Waiting == 1 ? TEXT("") : TEXT("s")) : TEXT("Start the tournament!")));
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
