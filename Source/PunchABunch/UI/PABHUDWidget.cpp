// Copyright Punch A Bunch.
#include "UI/PABHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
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

	USizeBox* Sized(UWidgetTree* Tree, UWidget* Content, float Width, float Height = 0.f)
	{
		return Cast<USizeBox>(PABUI::Sized(Tree, Content, Width, Height));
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
		Card.Root = T->ConstructWidget<UBorder>(UBorder::StaticClass()); // brush set per player in UpdateCards
		Card.Root->SetPadding(FMargin(8.f));
		UVerticalBox* V = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Card.Name = PABUI::Text(T, TEXT("Wizard"), 17, FLinearColor::White, true);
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
		Card.Wins = PABUI::Text(T, TEXT(""), 16, PABUI::Gold, true);
		V->AddChildToVerticalBox(Card.Wins)->SetHorizontalAlignment(HAlign_Center);
		Card.Root->SetContent(V);
		CardRow->AddChildToHorizontalBox(Sized(T, Card.Root, 132.f))->SetPadding(FMargin(5.f, 0.f));
		Card.Root->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Center banner
	UVerticalBox* Banner = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Place(Root, Banner, FAnchors(0.5f, 0.24f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	BannerBig = PABUI::Title(T, TEXT(""), 68);
	BannerBig->SetJustification(ETextJustify::Center);
	BannerSmall = PABUI::Text(T, TEXT(""), 26, PABUI::Ink, true);
	BannerSmall->SetJustification(ETextJustify::Center);
	Banner->AddChildToVerticalBox(BannerBig)->SetHorizontalAlignment(HAlign_Center);
	Banner->AddChildToVerticalBox(BannerSmall)->SetHorizontalAlignment(HAlign_Center);
	Banner->SetVisibility(ESlateVisibility::HitTestInvisible);

	ThornText = PABUI::Text(T, TEXT(""), 20, FLinearColor(0.6f, 1.f, 0.3f), true);
	Place(Root, ThornText, FAnchors(0.5f, 1.f), FVector2D(0.5f, 1.f), FVector2D(0.f, -30.f));

	UTextBlock* Help = PABUI::Text(T, TEXT("Hold W to fly  -  Mouse steer  -  Space boost  -  Tab scores  -  Esc menu"), 12, FLinearColor(1, 1, 1, 0.8f), true);
	Place(Root, Help, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-20.f, -12.f));

	// Scoreboard
	// Scoreboard (Artboard/styles_menu_03): plaque over a panel of framed rows with rank badges.
	ScorePanel = T->ConstructWidget<UBorder>(UBorder::StaticClass());
	ScorePanel->SetBrush(PABUI::RoundedBrush(FLinearColor::Transparent, 0.f));
	ScorePanel->SetPadding(FMargin(0.f));
	UVerticalBox* ScoreOuter = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* PlaqueText = nullptr;
	ScoreOuter->AddChildToVerticalBox(PABUI::Plaque(T, TEXT("Scoreboard"), 52, &PlaqueText, 520.f, 1.25f))->SetHorizontalAlignment(HAlign_Center);
	ScoreTitle = PlaqueText;
	UBorder* ScoreBody = PABUI::Panel(T, 30.f);
	ScoreOuter->AddChildToVerticalBox(ScoreBody);
	UVerticalBox* SV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	const float ColWidths[NumScoreCols] = { 64.f, 240.f, 110.f, 130.f, 100.f, 110.f };
	for (int32 r = 0; r < MaxCards + 1; ++r)
	{
		FScoreRow& Row = ScoreRows[r];
		Row.Root = T->ConstructWidget<UBorder>(UBorder::StaticClass());
		Row.Root->SetBrush(r == 0 ? PABUI::RoundedBrush(FLinearColor::Transparent, 0.f) : PABUI::RowBrush(false));
		Row.Root->SetPadding(FMargin(14.f, 4.f));
		UHorizontalBox* H = T->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		for (int32 c = 0; c < NumScoreCols; ++c)
		{
			Row.Cols[c] = PABUI::Text(T, TEXT(""), r == 0 ? 16 : 22, r == 0 ? PABUI::Gold : PABUI::Ink, true);
			if (c != 1)
			{
				Row.Cols[c]->SetJustification(ETextJustify::Center);
			}
			UWidget* Cell = Row.Cols[c];
			if (c == 0 && r > 0)
			{
				// Rank number on a hexagonal badge.
				UOverlay* BadgeO = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
				Row.Badge = T->ConstructWidget<UImage>(UImage::StaticClass());
				Row.Badge->SetBrush(PABUI::RankBrush(4, 54.f));
				UOverlaySlot* BS = BadgeO->AddChildToOverlay(Row.Badge);
				BS->SetHorizontalAlignment(HAlign_Center);
				BS->SetVerticalAlignment(VAlign_Center);
				Row.Cols[c]->SetFont(PABUI::Font(22, FName(TEXT("Black"))));
				UOverlaySlot* NS = BadgeO->AddChildToOverlay(Row.Cols[c]);
				NS->SetHorizontalAlignment(HAlign_Center);
				NS->SetVerticalAlignment(VAlign_Center);
				Cell = BadgeO;
			}
			H->AddChildToHorizontalBox(Sized(T, Cell, ColWidths[c]))->SetVerticalAlignment(VAlign_Center);
		}
		Row.Root->SetContent(H);
		SV->AddChildToVerticalBox(r == 0 ? static_cast<UWidget*>(Row.Root) : Sized(T, Row.Root, 0.f, 56.f))->SetPadding(FMargin(0, 2));
	}
	AwardsText = PABUI::Text(T, TEXT(""), 18, PABUI::Ink, true);
	SV->AddChildToVerticalBox(AwardsText)->SetPadding(FMargin(0, 12, 0, 0));
	// Final scoreboard only: the host takes everybody back to the lobby.
	LobbyButton = UPABButton::Make(T, TEXT("Back to the lobby"), 26, EPABButton::Primary, [this]()
	{
		APABPlayerController* PC = GetOwningPlayer<APABPlayerController>();
		if (PC && !bLobbyRequested)
		{
			bLobbyRequested = true;
			LobbyButton->SetIsEnabled(false);
			LobbyButton->SetCaption(TEXT("Flying back..."));
			PC->ServerReturnToLobby();
		}
	}, TEXT("T_UI_IconBack"));
	SV->AddChildToVerticalBox(Sized(T, LobbyButton, 440.f, 98.f))->SetHorizontalAlignment(HAlign_Center);
	LobbyButton->SetVisibility(ESlateVisibility::Collapsed);
	// Guests: a hold-to-confirm button; a bar fills behind the caption while it is held.
	LeaveHoldButton = UPABButton::Make(T, TEXT("Hold to leave the lobby"), 22, EPABButton::Secondary, nullptr);
	{
		// The bar fills the painted face of the button (inside the frame), not the glow margin.
		FButtonStyle HoldStyle = PABUI::ButtonStyle(EPABButton::Secondary);
		HoldStyle.SetNormalPadding(FMargin(22.f, 13.f));
		HoldStyle.SetPressedPadding(FMargin(22.f, 13.f));
		LeaveHoldButton->SetStyle(HoldStyle);
		UOverlay* Fill = T->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		UTextBlock* Caption = LeaveHoldButton->Label;
		if (UButtonSlot* FillSlot = Cast<UButtonSlot>(LeaveHoldButton->SetContent(Fill)))
		{
			// Let the bar span the whole button, not just the caption.
			FillSlot->SetHorizontalAlignment(HAlign_Fill);
			FillSlot->SetVerticalAlignment(VAlign_Fill);
			FillSlot->SetPadding(FMargin(0.f));
		}
		LeaveHoldProgress = T->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		FProgressBarStyle BarStyle;
		BarStyle.SetBackgroundImage(PABUI::RoundedBrush(FLinearColor::Transparent, 4.f));
		BarStyle.SetFillImage(PABUI::RoundedBrush(FLinearColor(1.f, 0.7f, 0.22f, 0.6f), 4.f));
		LeaveHoldProgress->SetWidgetStyle(BarStyle);
		LeaveHoldProgress->SetFillColorAndOpacity(FLinearColor::White);
		LeaveHoldProgress->SetPercent(0.f);
		LeaveHoldProgress->SetVisibility(ESlateVisibility::HitTestInvisible);
		UOverlaySlot* BarSlot = Fill->AddChildToOverlay(LeaveHoldProgress);
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
		BarSlot->SetVerticalAlignment(VAlign_Fill);
		UOverlaySlot* CaptionSlot = Fill->AddChildToOverlay(Caption);
		CaptionSlot->SetHorizontalAlignment(HAlign_Center);
		CaptionSlot->SetVerticalAlignment(VAlign_Center);
	}
	SV->AddChildToVerticalBox(Sized(T, LeaveHoldButton, 440.f, 98.f))->SetHorizontalAlignment(HAlign_Center);
	LeaveHoldButton->SetVisibility(ESlateVisibility::Collapsed);
	ScoreTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
	AwardsText->SetVisibility(ESlateVisibility::HitTestInvisible);
	ScoreRows[0].Root->SetVisibility(ESlateVisibility::HitTestInvisible);
	ScoreBody->SetContent(SV);
	ScorePanel->SetContent(ScoreOuter);
	ScorePanel->SetVisibility(ESlateVisibility::Collapsed);
	Place(Root, ScorePanel, FAnchors(0.5f, 0.6f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);

	// Pause menu
	PausePanel = PABUI::Panel(T, 34.f);
	UVerticalBox* PV = T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PV->AddChildToVerticalBox(PABUI::Title(T, TEXT("Take a breather"), 40))->SetHorizontalAlignment(HAlign_Center);
	UPABButton* Resume = UPABButton::Make(T, TEXT("Back to the brawl"), 26, EPABButton::Primary, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->SetMenuOpen(false); }
	}, TEXT("T_UI_IconPlay"));
	UPABButton* Leave = UPABButton::Make(T, TEXT("Leave to main menu"), 24, EPABButton::Secondary, [this]()
	{
		if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>()) { PC->LeaveGame(); }
	}, TEXT("T_UI_IconDoor"));
	UPABButton* OptionsButton = UPABButton::Make(T, TEXT("Settings"), 24, EPABButton::Secondary, [this]()
	{
		bOptionsOpen = true;
		if (OptionsWidget) { OptionsWidget->Refresh(); }
	}, TEXT("T_UI_IconGear"));
	PV->AddChildToVerticalBox(PABUI::Sized(T, PABUI::Sparkled(T, Resume, 42.f), 460.f, 112.f))->SetPadding(FMargin(0, 14, 0, 4));
	{
		UVerticalBoxSlot* S = PV->AddChildToVerticalBox(Sized(T, OptionsButton, 400.f, 94.f));
		S->SetPadding(FMargin(0, 4));
		S->SetHorizontalAlignment(HAlign_Center);
	}
	{
		UVerticalBoxSlot* S = PV->AddChildToVerticalBox(Sized(T, Leave, 400.f, 94.f));
		S->SetPadding(FMargin(0, 4));
		S->SetHorizontalAlignment(HAlign_Center);
	}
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
		Card.Wins->SetText(FText::FromString(GSForLives && GSForLives->RoundNumber > 0 ? FString::Printf(TEXT("%d pts"), PS->TotalPoints) : FString()));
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

void UPABHUDWidget::UpdateScoreboard(bool bVisible)
{
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	const bool bMatchEnd = GS && GS->Phase == EPABPhase::MatchEnd;
	// Only the final scoreboard takes clicks (its button); otherwise clicks must reach the game.
	ScorePanel->SetVisibility(!bVisible ? ESlateVisibility::Collapsed : (bMatchEnd ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::HitTestInvisible));
	if (!bVisible || !GS)
	{
		return;
	}
	const APABPlayerState* MyPS = GetOwningPlayerState<APABPlayerState>();
	const bool bHost = MyPS && MyPS->bIsHost;
	LobbyButton->SetVisibility(bMatchEnd && bHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	LeaveHoldButton->SetVisibility(bMatchEnd && !bHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	const bool bRoundOver = GS->Phase == EPABPhase::RoundEnd;

	// Round layout: this round's place, knockouts and points next to the tournament total.
	// Final layout: the whole tournament.
	static const TCHAR* RoundHeaders[NumScoreCols] = { TEXT("#"), TEXT("WIZARD"), TEXT("PLACE"), TEXT("KNOCKOUTS"), TEXT("ROUND"), TEXT("TOTAL") };
	static const TCHAR* FinalHeaders[NumScoreCols] = { TEXT("#"), TEXT("WIZARD"), TEXT("WINS"), TEXT("KNOCKOUTS"), TEXT("BONKS"), TEXT("POINTS") };
	for (int32 c = 0; c < NumScoreCols; ++c)
	{
		ScoreRows[0].Cols[c]->SetText(FText::FromString(bMatchEnd ? FinalHeaders[c] : RoundHeaders[c]));
	}

	TArray<APABPlayerState*> Standings;
	GS->GetStandings(Standings);
	int32 Position = 0;
	for (int32 r = 1; r < MaxCards + 1; ++r)
	{
		FScoreRow& Row = ScoreRows[r];
		if (!Standings.IsValidIndex(r - 1))
		{
			Row.Root->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const APABPlayerState* PS = Standings[r - 1];
		const APABPlayerState* Prev = r > 1 ? Standings[r - 2] : nullptr;
		const bool bTied = Prev && Prev->TotalPoints == PS->TotalPoints && Prev->RoundWins == PS->RoundWins && Prev->Kills == PS->Kills;
		Position = bTied ? Position : r;

		Row.Root->SetVisibility(ESlateVisibility::HitTestInvisible);
		Row.Root->SetBrush(PABUI::RowBrush(PS == MyPS));
		Row.Cols[0]->SetText(FText::AsNumber(Position));
		Row.Cols[0]->SetColorAndOpacity(FSlateColor(Position <= 3 ? FLinearColor(0.16f, 0.06f, 0.02f, 1.f) : PABUI::Ink));
		Row.Cols[0]->SetShadowColorAndOpacity(Position <= 3 ? FLinearColor(1.f, 1.f, 1.f, 0.45f) : FLinearColor(0.05f, 0.f, 0.08f, 0.8f));
		Row.Cols[0]->SetShadowOffset(FVector2D(0.f, 1.5f));
		if (Row.Badge) { Row.Badge->SetBrush(PABUI::RankBrush(Position, 54.f)); }
		Row.Cols[1]->SetText(FText::FromString(PS->GetPlayerName()));
		Row.Cols[1]->SetColorAndOpacity(FSlateColor(PAB::GetHouseColor(PS->ColorIndex)));
		if (bMatchEnd)
		{
			Row.Cols[2]->SetText(FText::AsNumber(PS->RoundWins));
			Row.Cols[3]->SetText(FText::AsNumber(PS->Kills));
			Row.Cols[4]->SetText(FText::AsNumber(PS->Bonks));
		}
		else
		{
			FString Place = PAB::GetPlaceName(PS->RoundPlace);
			if (PS->RoundPlace == 0 && PS->bInRound && PS->Lives > 0 && GS->Phase == EPABPhase::Playing)
			{
				Place = TEXT("flying");
			}
			Row.Cols[2]->SetText(FText::FromString(Place));
			Row.Cols[3]->SetText(FText::AsNumber(PS->RoundKills));
			Row.Cols[4]->SetText(FText::FromString(bRoundOver && PS->bInRound ? FString::Printf(TEXT("+%d"), PS->RoundPoints) : TEXT("-")));
		}
		Row.Cols[5]->SetText(FText::AsNumber(PS->TotalPoints));
	}

	FString Awards;
	if (bMatchEnd && Standings.Num() > 0)
	{
		auto Best = [&Standings](TFunctionRef<int32(const APABPlayerState*)> Stat) -> const APABPlayerState*
		{
			const APABPlayerState* B = nullptr;
			for (const APABPlayerState* P : Standings)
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

	FString Title = TEXT("Scoreboard");
	if (bMatchEnd)
	{
		Title = TEXT("Final Standings");
	}
	else if (GS->RoundNumber > 0)
	{
		Title = FString::Printf(TEXT("Round %d of %d"), GS->RoundNumber, GS->TotalRounds);
	}
	ScoreTitle->SetText(FText::FromString(Title));
}

void UPABHUDWidget::UpdateLeaveHold(float DeltaTime)
{
	const bool bActive = LeaveHoldButton->GetVisibility() == ESlateVisibility::Visible;
	if (!bActive || bLeaving || !LeaveHoldButton->IsPressed())
	{
		LeaveHeld = 0.f; // released early: start over
	}
	else
	{
		LeaveHeld += DeltaTime;
		if (LeaveHeld >= LeaveHoldTime)
		{
			bLeaving = true;
			LeaveHeld = LeaveHoldTime;
			LeaveHoldButton->SetCaption(TEXT("Leaving..."));
			PABAudio::Play(this, EPABSfx::Click, 0.8f, 0.f);
			if (APABPlayerController* PC = GetOwningPlayer<APABPlayerController>())
			{
				PC->LeaveGame();
			}
		}
	}
	LeaveHoldProgress->SetPercent(bLeaving ? 1.f : LeaveHeld / LeaveHoldTime);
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
		const FString RoundTitle = GS->IsLastRound() && GS->TotalRounds > 1 ? FString(TEXT("Final Round!")) : FString::Printf(TEXT("Round %d"), GS->RoundNumber);
		if (GS->PhaseEndTime <= 0.f)
		{
			// No end time yet: the server waits for wizards who are still loading the arena.
			LastCountdownBeat = 0;
			SetBanner(RoundTitle, TEXT("Waiting for all wizards to arrive..."), PABUI::Gold);
			break;
		}
		const FString Big = Left > UPABTuning::Get()->CountdownTime ? RoundTitle
			: FString::Printf(TEXT("%d"), FMath::Max(1, FMath::CeilToInt(Left)));
		const int32 Beat = Left > UPABTuning::Get()->CountdownTime ? 0 : FMath::Max(1, FMath::CeilToInt(Left));
		if (Beat != LastCountdownBeat && Beat > 0)
		{
			PABAudio::Play(this, EPABSfx::Countdown, 1.f, 0.f);
		}
		LastCountdownBeat = Beat;
		SetBanner(Big, FString::Printf(TEXT("Round %d of %d  -  %s  -  %s"), GS->RoundNumber, GS->TotalRounds, *GadgetStr, *GS->ArenaName), PABUI::Gold);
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
			SetBanner(TEXT(""), MyPS->RoundPlace > 0
				? FString::Printf(TEXT("Out of hats! You finished %s. Watching the others..."), *PAB::GetPlaceName(MyPS->RoundPlace))
				: FString(TEXT("Out of hats! Watching the others...")), FLinearColor::White);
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
		bool bSharedWin = false;
		for (const APABPlayerState* P : Players)
		{
			bSharedWin |= !W && P->bInRound && P->RoundPlace == 1;
		}
		const FString Big = W ? FString::Printf(TEXT("%s wins the round!"), *W->GetPlayerName())
			: (bSharedWin ? FString(TEXT("A shared victory!")) : FString(TEXT("Nobody stayed on their broom!")));
		SetBanner(Big, GS->IsLastRound() ? TEXT("Final standings coming up...") : TEXT("Next arena coming up..."),
			W ? PAB::GetHouseColor(W->ColorIndex) : FLinearColor::White);
		break;
	}
	case EPABPhase::MatchEnd:
	{
		const APABPlayerState* C = GS->Champion;
		SetBanner(C ? FString::Printf(TEXT("%s is the Grand Broom Champion!"), *C->GetPlayerName()) : TEXT("Tournament over!"),
			C ? FString::Printf(TEXT("%d points"), C->TotalPoints) : FString(),
			C ? PAB::GetHouseColor(C->ColorIndex) : PABUI::Gold);
		break;
	}
	}

	if (Rider)
	{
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
	UpdateScoreboard(bShowScores);
	UpdateLeaveHold(DeltaTime);
	if (!PC->IsMenuOpen())
	{
		bOptionsOpen = false;
	}
	PausePanel->SetVisibility(PC->IsMenuOpen() && !bOptionsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	OptionsWidget->SetVisibility(PC->IsMenuOpen() && bOptionsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
