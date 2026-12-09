// Copyright Punch A Bunch.
#include "UI/PABHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PABGameState.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "Gadgets/PABGadgets.h"
#include "Player/PABBroomMovementComponent.h"
#include "Player/PABPlayerController.h"
#include "Player/PABRider.h"
#include "UI/PABOptionsWidget.h"
#include "UI/PABUIStyle.h"
#include "FX/PABAudio.h"

namespace
{
	UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* W, FAnchors Anchors, FVector2D Alignment, FVector2D Pos)
	{
		UCanvasPanelSlot* S = Canvas->AddChildToCanvas(W);
		S->SetAnchors(Anchors);
		S->SetAlignment(Alignment);
		S->SetPosition(Pos);
		S->SetAutoSize(true);
		return S;
	}

	UProgressBar* MakeBar(UWidgetTree* Tree, const FLinearColor& Fill)
	{
		UProgressBar* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle Style;
		Style.SetBackgroundImage(PABUI::RoundedBrush(FLinearColor(0.2f, 0.1f, 0.05f, 0.6f), 8.f));
		Style.SetFillImage(PABUI::RoundedBrush(FLinearColor::White, 8.f));
		Bar->SetWidgetStyle(Style);
		Bar->SetFillColorAndOpacity(Fill);
		Bar->SetPercent(1.f);
		return Bar;
	}

	USizeBox* Sized(UWidgetTree* Tree, UWidget* Content, float Width, float Height = 0.f)
	{
		USizeBox* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f) { Box->SetWidthOverride(Width); }
		if (Height > 0.f) { Box->SetHeightOverride(Height); }
		Box->SetContent(Content);
		return Box;
	}
}

bool UPABHUDWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Build();
	}
	return bResult;
}

void UPABHUDWidget::Build()
{
	UWidgetTree* T = WidgetTree;
	Root = T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	T->RootWidget = Root;

	// Out-of-bounds frame: soft purple bars creeping in from the screen edges. No numbers – the timer is hidden.
	{
		const FAnchors EdgeAnchors[4] = { FAnchors(0.f, 0.f, 1.f, 0.f), FAnchors(0.f, 1.f, 1.f, 1.f), FAnchors(0.f, 0.f, 0.f, 1.f), FAnchors(1.f, 0.f, 1.f, 1.f) };
		const FVector2D EdgeAlign[4] = { FVector2D(0.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, 0.f), FVector2D(1.f, 0.f) };
		for (int32 i = 0; i < 4; ++i)
		{
			UBorder* Edge = T->ConstructWidget<UBorder>(UBorder::StaticClass());
			Edge->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 0.f));
			Edge->SetBrushColor(FLinearColor::Transparent);
			Edge->SetVisibility(ESlateVisibility::HitTestInvisible);
			UCanvasPanelSlot* S = Root->AddChildToCanvas(Edge);
			S->SetAnchors(EdgeAnchors[i]);
			S->SetAlignment(EdgeAlign[i]);
			const bool bHorizontal = i < 2;
			S->SetOffsets(bHorizontal ? FMargin(0.f, 0.f, 0.f, 110.f) : FMargin(0.f, 0.f, 110.f, 0.f));
			OOBEdges[i] = Edge;
		}
	}

	// Player cards along the top
	UHorizontalBox* CardRow = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Place(Root, CardRow, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FVector2D(0.f, 16.f));
	for (int32 i = 0; i < MaxCards; ++i)
	{
		FCard& Card = Cards[i];
		Card.Root = PABUI::Panel(T, PABUI::Parchment, 14.f, 8.f);
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card.Name = PABUI::Text(T, TEXT("Wizard"), 15, FLinearColor::White, true);
		Card.Name->SetJustification(ETextJustify::Center);
		V->AddChildToVerticalBox(Card.Name)->SetHorizontalAlignment(HAlign_Center);
		UHorizontalBox* Hats = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 h = 0; h < MaxHats; ++h)
		{
			UBorder* Hat = T->ConstructWidget<UBorder>(UBorder::StaticClass());
			Hat->SetBrush(PABUI::RoundedBrush(FLinearColor::White, 8.f, PABUI::Ink, 2.f));
			Card.Hats[h] = Hat;
			UHorizontalBoxSlot* HS = Hats->AddChildToHorizontalBox(Sized(T, Hat, 18.f, 18.f));
			HS->SetPadding(FMargin(2.f, 4.f));
		}
		V->AddChildToVerticalBox(Hats)->SetHorizontalAlignment(HAlign_Center);
		Card.Wins = PABUI::Text(T, TEXT(""), 13, PABUI::Gold, true);
		V->AddChildToVerticalBox(Card.Wins)->SetHorizontalAlignment(HAlign_Center);
		Card.Root->SetContent(V);
		CardRow->AddChildToHorizontalBox(Sized(T, Card.Root, 132.f))->SetPadding(FMargin(5.f, 0.f));
		Card.Root->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Center banner
	UVerticalBox* Banner = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Root, Banner, FAnchors(0.5f, 0.3f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	BannerBig = PABUI::Text(T, TEXT(""), 56, PABUI::Gold, true);
	BannerBig->SetJustification(ETextJustify::Center);
	BannerSmall = PABUI::Text(T, TEXT(""), 22, FLinearColor::White, true);
	BannerSmall->SetJustification(ETextJustify::Center);
	Banner->AddChildToVerticalBox(BannerBig)->SetHorizontalAlignment(HAlign_Center);
	Banner->AddChildToVerticalBox(BannerSmall)->SetHorizontalAlignment(HAlign_Center);
	Banner->SetVisibility(ESlateVisibility::HitTestInvisible);

	// Gadget badge bottom-left
	UBorder* GadgetPanel = PABUI::Panel(T, PABUI::Parchment, 20.f, 14.f);
	UVerticalBox* GV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GadgetName = PABUI::Text(T, TEXT("Gadget"), 24, PABUI::Gold);
	GadgetHint = PABUI::Text(T, TEXT(""), 12, PABUI::Ink);
	MeterLabel = PABUI::Text(T, TEXT("Mana"), 12, PABUI::Ink);
	MeterBar = MakeBar(T, FLinearColor(0.3f, 0.55f, 1.f));
	UTextBlock* BoostLabel = PABUI::Text(T, TEXT("Spark Burst (Space)"), 12, PABUI::Ink);
	BoostBar = MakeBar(T, FLinearColor(1.f, 0.6f, 0.1f));
	GV->AddChildToVerticalBox(GadgetName);
	GV->AddChildToVerticalBox(GadgetHint)->SetPadding(FMargin(0, 0, 0, 8));
	GV->AddChildToVerticalBox(MeterLabel);
	GV->AddChildToVerticalBox(Sized(T, MeterBar, 300.f, 14.f))->SetPadding(FMargin(0, 2, 0, 6));
	GV->AddChildToVerticalBox(BoostLabel);
	GV->AddChildToVerticalBox(Sized(T, BoostBar, 300.f, 14.f))->SetPadding(FMargin(0, 2, 0, 0));
	GadgetPanel->SetContent(GV);
	Place(Root, GadgetPanel, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(20.f, -20.f));

	ThornText = PABUI::Text(T, TEXT(""), 20, FLinearColor(0.6f, 1.f, 0.3f), true);
	Place(Root, ThornText, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -30.f));

	UTextBlock* Help = PABUI::Text(T, TEXT("Hold W to fly  -  Mouse steer  -  Space boost  -  Tab scores  -  Esc menu"), 12, FLinearColor(1, 1, 1, 0.8f), true);
	Place(Root, Help, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-20.f, -12.f));

	// Scoreboard
	ScorePanel = PABUI::Panel(T, PABUI::Parchment, 24.f, 24.f);
	UVerticalBox* SV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ScoreTitle = PABUI::Text(T, TEXT("Scores"), 30, PABUI::Gold);
	SV->AddChildToVerticalBox(ScoreTitle)->SetHorizontalAlignment(HAlign_Center);
	const float ColWidths[5] = { 220.f, 90.f, 90.f, 90.f, 90.f };
	for (int32 r = 0; r < MaxCards + 1; ++r)
	{
		FScoreRow& Row = ScoreRows[r];
		Row.Root = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 c = 0; c < 5; ++c)
		{
			Row.Cols[c] = PABUI::Text(T, TEXT(""), r == 0 ? 14 : 18, PABUI::Ink);
			Row.Root->AddChildToHorizontalBox(Sized(T, Row.Cols[c], ColWidths[c]));
		}
		SV->AddChildToVerticalBox(Row.Root)->SetPadding(FMargin(0, 3));
	}
	const TCHAR* Headers[5] = { TEXT("WIZARD"), TEXT("ROUNDS"), TEXT("KNOCKOUTS"), TEXT("BONKS"), TEXT("FALLS") };
	for (int32 c = 0; c < 5; ++c)
	{
		ScoreRows[0].Cols[c]->SetText(FText::FromString(Headers[c]));
	}
	AwardsText = PABUI::Text(T, TEXT(""), 16, PABUI::Ink);
	SV->AddChildToVerticalBox(AwardsText)->SetPadding(FMargin(0, 12, 0, 0));
	ScorePanel->SetContent(SV);
	ScorePanel->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, ScorePanel, FAnchors(0.5f, 0.6f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);

	// Pause menu
	PausePanel = PABUI::Panel(T, PABUI::Parchment, 24.f, 26.f);
	UVerticalBox* PV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PV->AddChildToVerticalBox(PABUI::Text(T, TEXT("Take a breather"), 30, PABUI::Gold))->SetHorizontalAlignment(HAlign_Center);
	UPABButton* Resume = UPABButton::Make(T, TEXT("Back to the brawl"), 20, FLinearColor(0.15f, 0.55f, 0.25f), [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->SetMenuOpen(false); }
	});
	UPABButton* Leave = UPABButton::Make(T, TEXT("Leave to main menu"), 20, PABUI::WaxRed, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->LeaveGame(); }
	});
	UPABButton* OptionsButton = UPABButton::Make(T, TEXT("Options"), 20, PABUI::ButtonBlue, [this]()
	{
		bOptionsOpen = true;
		if (OptionsWidget) { OptionsWidget->Refresh(); }
	});
	PV->AddChildToVerticalBox(Sized(T, Resume, 320.f))->SetPadding(FMargin(0, 14, 0, 6));
	PV->AddChildToVerticalBox(Sized(T, OptionsButton, 320.f))->SetPadding(FMargin(0, 6));
	PV->AddChildToVerticalBox(Sized(T, Leave, 320.f))->SetPadding(FMargin(0, 6));
	PausePanel->SetContent(PV);
	PausePanel->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, PausePanel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);

	OptionsWidget = CreateWidget<UPABOptionsWidget>(this, UPABOptionsWidget::StaticClass());
	OptionsWidget->OnBack = [this]() { bOptionsOpen = false; };
	OptionsWidget->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, OptionsWidget, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
}

void UPABHUDWidget::SetBanner(const FString& Big, const FString& Small, const FLinearColor& Color)
{
	BannerBig->SetText(FText::FromString(Big));
	BannerBig->SetColorAndOpacity(FSlateColor(Color));
	BannerSmall->SetText(FText::FromString(Small));
}

void UPABHUDWidget::UpdateCards(const TArray<APABPlayerState*>& Players)
{
	const APABGameState* GSForLives = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	const int32 MaxLives = FMath::Clamp(GSForLives ? GSForLives->LivesPerRound : UPABTuning::Get()->LivesPerRound, 1, MaxHats);
	for (int32 i = 0; i < MaxCards; ++i)
	{
		FCard& Card = Cards[i];
		if (!Players.IsValidIndex(i))
		{
			Card.Root->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const APABPlayerState* PS = Players[i];
		const FLinearColor House = PAB::GetHouseColor(PS->ColorIndex);
		Card.Root->SetVisibility(ESlateVisibility::HitTestInvisible);
		Card.Root->SetBrush(PABUI::RoundedBrush(FLinearColor(House.R * 0.8f, House.G * 0.8f, House.B * 0.8f, PS->Lives > 0 ? 0.92f : 0.45f), 14.f, PABUI::Ink, 3.f));
		Card.Name->SetText(FText::FromString(PS->GetPlayerName()));
		Card.Wins->SetText(FText::FromString(PS->RoundWins > 0 ? FString::Printf(TEXT("Rounds won: %d"), PS->RoundWins) : FString()));
		for (int32 h = 0; h < MaxHats; ++h)
		{
			UBorder* Hat = Card.Hats[h];
			if (h >= MaxLives)
			{
				Hat->SetVisibility(ESlateVisibility::Collapsed);
				continue;
			}
			Hat->SetVisibility(ESlateVisibility::HitTestInvisible);
			const bool bHasLife = h < PS->Lives;
			Hat->SetBrushColor(bHasLife ? PABUI::Gold : FLinearColor(0.15f, 0.12f, 0.2f, 0.6f));
		}
	}
}

void UPABHUDWidget::UpdateScoreboard(const TArray<APABPlayerState*>& Players, bool bVisible, bool bMatchEnd)
{
	ScorePanel->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bVisible)
	{
		return;
	}
	TArray<APABPlayerState*> Sorted = Players;
	Sorted.Sort([](const APABPlayerState& A, const APABPlayerState& B)
	{
		return A.RoundWins != B.RoundWins ? A.RoundWins > B.RoundWins : A.Kills > B.Kills;
	});
	for (int32 r = 1; r < MaxCards + 1; ++r)
	{
		FScoreRow& Row = ScoreRows[r];
		if (!Sorted.IsValidIndex(r - 1))
		{
			Row.Root->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const APABPlayerState* PS = Sorted[r - 1];
		Row.Root->SetVisibility(ESlateVisibility::HitTestInvisible);
		Row.Cols[0]->SetText(FText::FromString(PS->GetPlayerName()));
		Row.Cols[0]->SetColorAndOpacity(FSlateColor(PAB::GetHouseColor(PS->ColorIndex)));
		Row.Cols[1]->SetText(FText::AsNumber(PS->RoundWins));
		Row.Cols[2]->SetText(FText::AsNumber(PS->Kills));
		Row.Cols[3]->SetText(FText::AsNumber(PS->Bonks));
		Row.Cols[4]->SetText(FText::AsNumber(PS->HazardDeaths));
	}

	FString Awards;
	if (bMatchEnd && Players.Num() > 0)
	{
		auto Best = [&Players](TFunctionRef<int32(const APABPlayerState*)> Stat) -> const APABPlayerState*
		{
			const APABPlayerState* B = nullptr;
			for (const APABPlayerState* P : Players)
			{
				if (!B || Stat(P) > Stat(B)) { B = P; }
			}
			return B && Stat(B) > 0 ? B : nullptr;
		};
		if (const APABPlayerState* P = Best([](const APABPlayerState* S) { return S->Bonks; }))
		{
			Awards += FString::Printf(TEXT("Busiest Glove: %s (%d bonks)\n"), *P->GetPlayerName(), P->Bonks);
		}
		if (const APABPlayerState* P = Best([](const APABPlayerState* S) { return S->Kills; }))
		{
			Awards += FString::Printf(TEXT("Menace of the Skies: %s (%d knockouts)\n"), *P->GetPlayerName(), P->Kills);
		}
		if (const APABPlayerState* P = Best([](const APABPlayerState* S) { return S->HazardDeaths; }))
		{
			Awards += FString::Printf(TEXT("Clumsiest Broom: %s (%d falls)"), *P->GetPlayerName(), P->HazardDeaths);
		}
	}
	AwardsText->SetText(FText::FromString(Awards));
	ScoreTitle->SetText(FText::FromString(bMatchEnd ? TEXT("Final Scores") : TEXT("Scores")));
}

void UPABHUDWidget::UpdateHUD(float DeltaTime)
{
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	APABPlayerController* PC = GetOwningPlayer<APABPlayerController>();
	if (!GS || !PC)
	{
		return;
	}
	const APABPlayerState* MyPS = PC->GetPlayerState<APABPlayerState>();
	const APABRider* Rider = Cast<APABRider>(PC->GetPawn());

	TArray<APABPlayerState*> Players;
	GS->GetSortedPlayers(Players);
	UpdateCards(Players);

	// Phase banner
	const int32 PhaseInt = static_cast<int32>(GS->Phase);
	if (PhaseInt != LastPhase)
	{
		if (GS->Phase == EPABPhase::Playing)
		{
			FlyTextTime = 1.2f;
			PABAudio::Play(this, EPABSfx::Go, 1.f, 0.f);
		}
		else if (GS->Phase == EPABPhase::RoundEnd || GS->Phase == EPABPhase::MatchEnd)
		{
			PABAudio::Play(this, EPABSfx::RoundWin, 1.f, 0.f);
		}
		LastPhase = PhaseInt;
	}
	FlyTextTime = FMath::Max(0.f, FlyTextTime - DeltaTime);

	const FString GadgetStr = PAB::GetGadgetName(GS->CurrentGadget);
	switch (GS->Phase)
	{
	case EPABPhase::Lobby:
	{
		const bool bHost = MyPS && MyPS->bIsHost;
		SetBanner(FString::Printf(TEXT("%s"), *GS->ArenaName),
			bHost ? FString::Printf(TEXT("Lobby - %d wizard(s). Press ENTER to start the match.  Keys 1/2/3 try gadgets."), Players.Num())
			      : FString::Printf(TEXT("Lobby - %d wizard(s). Warm up while the host starts the match!"), Players.Num()),
			PABUI::Gold);
		break;
	}
	case EPABPhase::Countdown:
	{
		const float Left = GS->GetPhaseTimeLeft();
		const FString Big = Left > UPABTuning::Get()->CountdownTime ? FString::Printf(TEXT("Round %d"), GS->RoundNumber)
			: FString::Printf(TEXT("%d"), FMath::Max(1, FMath::CeilToInt(Left)));
		const int32 Beat = Left > UPABTuning::Get()->CountdownTime ? 0 : FMath::Max(1, FMath::CeilToInt(Left));
		if (Beat != LastCountdownBeat && Beat > 0)
		{
			PABAudio::Play(this, EPABSfx::Countdown, 1.f, 0.f);
		}
		LastCountdownBeat = Beat;
		SetBanner(Big, FString::Printf(TEXT("Round %d  -  %s  -  %s"), GS->RoundNumber, *GadgetStr, *GS->ArenaName), PABUI::Gold);
		break;
	}
	case EPABPhase::Playing:
	{
		if (FlyTextTime > 0.f)
		{
			SetBanner(TEXT("FLY!"), FString(), PABUI::Gold);
		}
		else if (MyPS && MyPS->Lives <= 0)
		{
			SetBanner(TEXT(""), TEXT("Out of hats! Watching the others..."), FLinearColor::White);
		}
		else if (Rider && Rider->IsDead())
		{
			SetBanner(TEXT("Poof!"), TEXT("Your broom is being re-enchanted..."), FLinearColor(0.8f, 0.6f, 1.f));
		}
		else
		{
			SetBanner(TEXT(""), TEXT(""), FLinearColor::White);
		}
		break;
	}
	case EPABPhase::RoundEnd:
	{
		const APABPlayerState* W = GS->RoundWinner;
		SetBanner(W ? FString::Printf(TEXT("%s wins the round!"), *W->GetPlayerName()) : TEXT("Nobody stayed on their broom!"),
			TEXT("Next arena coming up..."), W ? PAB::GetHouseColor(W->ColorIndex) : FLinearColor::White);
		break;
	}
	case EPABPhase::MatchEnd:
	{
		const APABPlayerState* W = GS->RoundWinner;
		SetBanner(W ? FString::Printf(TEXT("%s is the Grand Broom Champion!"), *W->GetPlayerName()) : TEXT("Match over!"),
			TEXT("Back to the lobby soon..."), W ? PAB::GetHouseColor(W->ColorIndex) : PABUI::Gold);
		break;
	}
	}

	// Gadget badge
	GadgetName->SetText(FText::FromString(GadgetStr));
	GadgetHint->SetText(FText::FromString(PAB::GetGadgetHint(GS->CurrentGadget)));
	if (Rider)
	{
		if (const UPABGadgetComponent* G = Rider->GetActiveGadget())
		{
			MeterBar->SetPercent(G->Meter);
			switch (GS->CurrentGadget)
			{
			case EPABGadget::Magnet:
				MeterLabel->SetText(FText::FromString(TEXT("Lodestone mana")));
				MeterBar->SetFillColorAndOpacity(FLinearColor(0.3f, 0.55f, 1.f));
				break;
			case EPABGadget::Glove:
				MeterLabel->SetText(FText::FromString(G->bActiveState ? TEXT("Charging haymaker!") : TEXT("Glove ready")));
				MeterBar->SetFillColorAndOpacity(G->bActiveState ? FLinearColor(1.f, 0.2f, 0.1f) : FLinearColor(0.9f, 0.3f, 0.3f));
				break;
			case EPABGadget::Lance:
				MeterLabel->SetText(FText::FromString(Rider->IsModifierActive() ? TEXT("Lance LOWERED") : TEXT("Thrust ready")));
				MeterBar->SetFillColorAndOpacity(FLinearColor(1.f, 0.45f, 0.9f));
				break;
			default:
				break;
			}
		}
		if (const UPABBroomMovementComponent* Move = Rider->GetBroomMovement())
		{
			BoostBar->SetPercent(Move->GetBoostReadyAlpha());
		}
		const int32 Thorns = Rider->GetThornHits();
		ThornText->SetText(FText::FromString(Thorns > 0 ? FString::Printf(TEXT("Prickled %d / %d"), Thorns, UPABTuning::Get()->BrambleHitsToKill) : FString()));
		OOBShown = FMath::FInterpTo(OOBShown, Rider->IsDead() ? 0.f : Rider->GetOutOfBoundsAlpha(), DeltaTime, 8.f);
		const float Pulse = 0.85f + 0.15f * FMath::Sin(GetWorld()->GetTimeSeconds() * (4.f + OOBShown * 10.f));
		for (UBorder* Edge : OOBEdges)
		{
			if (Edge)
			{
				Edge->SetBrushColor(FLinearColor(0.25f, 0.05f, 0.4f, FMath::Clamp(OOBShown * 0.75f * Pulse, 0.f, 0.75f)));
			}
		}
	}

	const bool bShowScores = PC->IsScoreboardHeld() || GS->Phase == EPABPhase::RoundEnd || GS->Phase == EPABPhase::MatchEnd;
	UpdateScoreboard(Players, bShowScores, GS->Phase == EPABPhase::MatchEnd);
	if (!PC->IsMenuOpen())
	{
		bOptionsOpen = false;
	}
	PausePanel->SetVisibility(PC->IsMenuOpen() && !bOptionsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	OptionsWidget->SetVisibility(PC->IsMenuOpen() && bOptionsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
