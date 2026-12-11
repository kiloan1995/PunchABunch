// Copyright Punch A Bunch.
#include "UI/PABHUDWidget.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Core/PABGameState.h"
#include "Core/PABGameUserSettings.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "FX/PABAudio.h"
#include "Gadgets/PABGadgets.h"
#include "Player/PABPlayerController.h"
#include "Player/PABRider.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/PABPauseMenuWidget.h"
#include "UI/PABRowWidgets.h"
#include "UI/PABWidgets.h"

void UPABHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	CardRow->ClearChildren();
	ScoreList->ClearChildren();
	for (int32 i = 0; i < MaxPlayers; ++i)
	{
		if (CardClass)
		{
			UPABPlayerCard* Card = CreateWidget<UPABPlayerCard>(this, CardClass);
			Card->SetVisibility(ESlateVisibility::Collapsed);
			CardRow->AddChild(Card);
			Cards.Add(Card);
		}
		if (ScoreRowClass)
		{
			UPABScoreRow* Row = CreateWidget<UPABScoreRow>(this, ScoreRowClass);
			Row->SetVisibility(ESlateVisibility::Collapsed);
			ScoreList->AddChild(Row);
			ScoreRows.Add(Row);
		}
	}

	LobbyButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		APABPlayerController* PC = GetOwningPlayer<APABPlayerController>();
		if (PC && !bLobbyRequested)
		{
			bLobbyRequested = true;
			LobbyButton->SetButtonEnabled(false);
			LobbyButton->SetCaption(TEXT("Flying back..."));
			PC->ServerReturnToLobby();
		}
	});
	LobbyButton->SetVisibility(ESlateVisibility::Collapsed);
	LeaveHoldButton->SetVisibility(ESlateVisibility::Collapsed);
	LeaveHoldButton->SetProgress(0.f);
	ScorePanel->SetVisibility(ESlateVisibility::Collapsed);
	OutOfBounds->SetRenderOpacity(0.f);
	SetBanner(FString(), FString(), BannerColor);
}

namespace
{
	FString KeyName(EPABKeyAction Action)
	{
		const UPABGameUserSettings* S = UPABGameUserSettings::Get();
		return (S ? S->GetKey(Action) : UPABGameUserSettings::GetDefaultKey(Action)).GetDisplayName().ToString();
	}
}

void UPABHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	KeyBindingsHandle = UPABGameUserSettings::OnKeyBindingsChanged.AddUObject(this, &UPABHUDWidget::UpdateControlsHelp);
	UpdateControlsHelp();
}

void UPABHUDWidget::NativeDestruct()
{
	UPABGameUserSettings::OnKeyBindingsChanged.Remove(KeyBindingsHandle);
	Super::NativeDestruct();
}

void UPABHUDWidget::UpdateControlsHelp()
{
	if (ControlsHelp)
	{
		ControlsHelp->SetText(FText::FromString(FString::Printf(TEXT("Hold %s to fly  -  Mouse steer  -  Hold %s to lower lance & boost  -  %s scores  -  Esc menu"),
			*KeyName(EPABKeyAction::Fly), *KeyName(EPABKeyAction::GadgetAlt), *KeyName(EPABKeyAction::Scoreboard))));
	}
}

void UPABHUDWidget::SetBanner(const FString& Big, const FString& Small, const FLinearColor& Color)
{
	const FText BigText = FText::FromString(Big);
	if (!BigText.EqualTo(BannerBig->GetText()) && !Big.IsEmpty() && BannerPop)
	{
		PlayAnimation(BannerPop);
	}
	BannerBig->SetText(BigText);
	BannerBig->SetColorAndOpacity(FSlateColor(Color));
	BannerSmall->SetText(FText::FromString(Small));
}

void UPABHUDWidget::UpdateCards(const TArray<APABPlayerState*>& Players)
{
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	const int32 MaxLives = FMath::Clamp(GS ? GS->LivesPerRound : UPABTuning::Get()->LivesPerRound, 1, MaxHats);
	const bool bShowPoints = GS && GS->RoundNumber > 0;
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		if (!Players.IsValidIndex(i))
		{
			Cards[i]->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		Cards[i]->SetVisibility(ESlateVisibility::HitTestInvisible);
		Cards[i]->SetPlayer(Players[i], MaxLives, bShowPoints);
	}
}

void UPABHUDWidget::UpdateScoreboard(bool bVisible)
{
	const APABGameState* GS = GetWorld() ? GetWorld()->GetGameState<APABGameState>() : nullptr;
	const bool bMatchEnd = GS && GS->Phase == EPABPhase::MatchEnd;
	// Only the final scoreboard takes clicks (its button); otherwise clicks must reach the game.
	ScorePanel->SetVisibility(!bVisible ? ESlateVisibility::Collapsed : (bMatchEnd ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::HitTestInvisible));
	if (bVisible && !bScoreboardShown && ScoreboardIn)
	{
		PlayAnimation(ScoreboardIn);
	}
	bScoreboardShown = bVisible;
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
	static const FString RoundHeaders[UPABScoreRow::NumCols] = { TEXT("#"), TEXT("WIZARD"), TEXT("PLACE"), TEXT("KNOCKOUTS"), TEXT("ROUND"), TEXT("TOTAL") };
	static const FString FinalHeaders[UPABScoreRow::NumCols] = { TEXT("#"), TEXT("WIZARD"), TEXT("WINS"), TEXT("KNOCKOUTS"), TEXT("BONKS"), TEXT("POINTS") };
	ScoreHeader->SetColumns(bMatchEnd ? FinalHeaders : RoundHeaders);

	TArray<APABPlayerState*> Standings;
	GS->GetStandings(Standings);
	int32 Position = 0;
	for (int32 r = 0; r < ScoreRows.Num(); ++r)
	{
		UPABScoreRow* Row = ScoreRows[r];
		if (!Standings.IsValidIndex(r))
		{
			Row->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const APABPlayerState* PS = Standings[r];
		const APABPlayerState* Prev = r > 0 ? Standings[r - 1] : nullptr;
		const bool bTied = Prev && Prev->TotalPoints == PS->TotalPoints && Prev->RoundWins == PS->RoundWins && Prev->Kills == PS->Kills;
		Position = bTied ? Position : r + 1;

		FString Cols[UPABScoreRow::NumCols];
		Cols[0] = FString::FromInt(Position);
		Cols[1] = PS->GetPlayerName();
		if (bMatchEnd)
		{
			Cols[2] = FString::FromInt(PS->RoundWins);
			Cols[3] = FString::FromInt(PS->Kills);
			Cols[4] = FString::FromInt(PS->Bonks);
		}
		else
		{
			Cols[2] = PAB::GetPlaceName(PS->RoundPlace);
			if (PS->RoundPlace == 0 && PS->bInRound && PS->Lives > 0 && GS->Phase == EPABPhase::Playing)
			{
				Cols[2] = TEXT("flying");
			}
			Cols[3] = FString::FromInt(PS->RoundKills);
			Cols[4] = bRoundOver && PS->bInRound ? FString::Printf(TEXT("+%d"), PS->RoundPoints) : TEXT("-");
		}
		Cols[5] = FString::FromInt(PS->TotalPoints);
		Row->SetVisibility(ESlateVisibility::HitTestInvisible);
		Row->SetColumns(Cols);
		Row->SetRowLook(Position, PS == MyPS, PAB::GetHouseColor(PS->ColorIndex));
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
			Awards += FString::Printf(TEXT("Most Bonks: %s (%d bonks)\n"), *P->GetPlayerName(), P->Bonks);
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
	AwardsText->SetVisibility(Awards.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	FString Title = TEXT("Scoreboard");
	if (bMatchEnd)
	{
		Title = TEXT("Final Standings");
	}
	else if (GS->RoundNumber > 0)
	{
		Title = FString::Printf(TEXT("Round %d of %d"), GS->RoundNumber, GS->TotalRounds);
	}
	ScoreTitle->SetCaption(Title);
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
	LeaveHoldButton->SetProgress(bLeaving ? 1.f : LeaveHeld / LeaveHoldTime);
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
		SetBanner(GS->ArenaName,
			bHost ? FString::Printf(TEXT("Lobby - %d wizard(s). Press %s to start the match.%s"), Players.Num(), *KeyName(EPABKeyAction::StartMatch).ToUpper(),
				static_cast<int32>(EPABGadget::MAX) > 1 ? *FString::Printf(TEXT("  Keys 1-%d try weapons."), static_cast<int32>(EPABGadget::MAX)) : TEXT(""))
			      : FString::Printf(TEXT("Lobby - %d wizard(s). Warm up while the host starts the match!"), Players.Num()),
			BannerColor);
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
			SetBanner(RoundTitle, TEXT("Waiting for all wizards to arrive..."), BannerColor);
			break;
		}
		const float CountdownTime = UPABTuning::Get()->CountdownTime;
		const int32 Beat = Left > CountdownTime ? 0 : FMath::Max(1, FMath::CeilToInt(Left));
		if (Beat != LastCountdownBeat && Beat > 0)
		{
			PABAudio::Play(this, EPABSfx::Countdown, 1.f, 0.f);
		}
		LastCountdownBeat = Beat;
		SetBanner(Beat > 0 ? FString::FromInt(Beat) : RoundTitle,
			FString::Printf(TEXT("Round %d of %d  -  %s  -  %s"), GS->RoundNumber, GS->TotalRounds, *GadgetStr, *GS->ArenaName), BannerColor);
		break;
	}
	case EPABPhase::Playing:
	{
		if (FlyTextTime > 0.f)
		{
			SetBanner(TEXT("FLY!"), FString(), BannerColor);
		}
		else if (MyPS && MyPS->Lives <= 0)
		{
			SetBanner(FString(), MyPS->RoundPlace > 0
				? FString::Printf(TEXT("Out of hats! You finished %s. Watching the others..."), *PAB::GetPlaceName(MyPS->RoundPlace))
				: FString(TEXT("Out of hats! Watching the others...")), BannerNeutralColor);
		}
		else if (Rider && Rider->IsDead())
		{
			SetBanner(TEXT("Poof!"), TEXT("Your broom is being re-enchanted..."), BannerRespawnColor);
		}
		else
		{
			SetBanner(FString(), FString(), BannerNeutralColor);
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
			W ? PAB::GetHouseColor(W->ColorIndex) : BannerNeutralColor);
		break;
	}
	case EPABPhase::MatchEnd:
	{
		const APABPlayerState* C = GS->Champion;
		SetBanner(C ? FString::Printf(TEXT("%s is the Grand Broom Champion!"), *C->GetPlayerName()) : TEXT("Tournament over!"),
			C ? FString::Printf(TEXT("%d points"), C->TotalPoints) : FString(),
			C ? PAB::GetHouseColor(C->ColorIndex) : BannerColor);
		break;
	}
	}

	if (Rider)
	{
		const int32 Thorns = Rider->GetThornHits();
		ThornText->SetText(FText::FromString(Thorns > 0 ? FString::Printf(TEXT("Prickled %d / %d"), Thorns, UPABTuning::Get()->BrambleHitsToKill) : FString()));
		OOBShown = FMath::FInterpTo(OOBShown, Rider->IsDead() ? 0.f : Rider->GetOutOfBoundsAlpha(), DeltaTime, 8.f);
		const float Pulse = 0.85f + 0.15f * FMath::Sin(GetWorld()->GetTimeSeconds() * (4.f + OOBShown * 10.f));
		OutOfBounds->SetRenderOpacity(FMath::Clamp(OOBShown * Pulse, 0.f, 1.f));
	}

	const bool bShowScores = PC->IsScoreboardHeld() || GS->Phase == EPABPhase::RoundEnd || GS->Phase == EPABPhase::MatchEnd;
	UpdateScoreboard(bShowScores);
	UpdateLeaveHold(DeltaTime);
	if (PC->IsMenuOpen() != bPauseMenuOpen)
	{
		bPauseMenuOpen = PC->IsMenuOpen();
		if (UPABMenuSubsystem* Menus = UPABMenuSubsystem::Get(PC))
		{
			if (bPauseMenuOpen)
			{
				Menus->OpenRootMenu(PauseMenuClass);
			}
			else
			{
				Menus->CloseAllMenus();
			}
		}
	}
}
