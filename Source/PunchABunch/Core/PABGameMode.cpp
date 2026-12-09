// Copyright Punch A Bunch.
#include "Core/PABGameMode.h"

#include "Arena/PABArenaIsland.h"
#include "Arena/PABBurningBarrel.h"
#include "Core/PABGameInstance.h"
#include "Core/PABGameState.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Player/PABPlayerController.h"
#include "Player/PABRider.h"
#include "TimerManager.h"

APABGameMode::APABGameMode()
{
	DefaultPawnClass = APABRider::StaticClass();
	PlayerControllerClass = APABPlayerController::StaticClass();
	PlayerStateClass = APABPlayerState::StaticClass();
	GameStateClass = APABGameState::StaticClass();
	bUseSeamlessTravel = true;
	PrimaryActorTick.bCanEverTick = true;
}

float APABGameMode::Now() const
{
	const AGameStateBase* GS = GetGameState<AGameStateBase>();
	return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

APABGameState* APABGameMode::GetPABGameState() const
{
	return GetGameState<APABGameState>();
}

UPABGameInstance* APABGameMode::GetPABGameInstance() const
{
	return Cast<UPABGameInstance>(GetGameInstance());
}

int32 APABGameMode::GetLivesPerRound() const
{
	const UPABGameInstance* GI = GetPABGameInstance();
	return FMath::Max(1, GI ? GI->MatchSettings.LivesPerRound : UPABTuning::Get()->LivesPerRound);
}

EPABGadget APABGameMode::GadgetForRound(int32 RoundIndex)
{
	return static_cast<EPABGadget>(FMath::Abs(RoundIndex) % static_cast<int32>(EPABGadget::MAX));
}

void APABGameMode::BeginPlay()
{
	Super::BeginPlay();

	for (TActorIterator<APABArenaIsland> It(GetWorld()); It; ++It)
	{
		Island = *It;
		break;
	}

	APABGameState* GS = GetPABGameState();
	UPABGameInstance* GI = GetPABGameInstance();
	const UPABTuning* T = UPABTuning::Get();
	GS->RoundsToWin = GI ? FMath::Max(1, GI->MatchSettings.RoundsToWin) : T->RoundsToWin;
	GS->LivesPerRound = GetLivesPerRound();
	GS->ArenaName = Island ? Island->ArenaName : TEXT("Arena");

	if (GI && GI->bMatchInProgress)
	{
		GS->RoundNumber = GI->RoundIndex + 1;
		GS->CurrentGadget = GadgetForRound(GI->RoundIndex);
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (APABPlayerState* P = Cast<APABPlayerState>(PS))
			{
				P->Lives = GetLivesPerRound();
			}
		}
		// Extra time so every client finishes loading the arena.
		SetPhase(EPABPhase::Countdown, T->CountdownTime + 2.f);
	}
	else
	{
		GS->CurrentGadget = GI ? GI->LobbyGadget : EPABGadget::Glove;
		SetPhase(EPABPhase::Lobby, 0.f);
	}

	// Test helper: -PABIgniteBarrels lights every barrel a few seconds after the map starts.
	if (FParse::Param(FCommandLine::Get(), TEXT("PABIgniteBarrels")))
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			for (TActorIterator<APABBurningBarrel> It(GetWorld()); It; ++It)
			{
				It->Ignite(nullptr, 8.f);
			}
		}), 4.f, false);
	}
}

void APABGameMode::SetPhase(EPABPhase NewPhase, float Duration)
{
	APABGameState* GS = GetPABGameState();
	GS->Phase = NewPhase;
	GS->PhaseEndTime = Duration > 0.f ? Now() + Duration : 0.f;
	bRoundResolved = NewPhase != EPABPhase::Playing && NewPhase != EPABPhase::Countdown;
}

void APABGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APABGameState* GS = GetPABGameState();
	if (!GS)
	{
		return;
	}
	const UPABTuning* T = UPABTuning::Get();
	const bool bTimeUp = GS->PhaseEndTime > 0.f && Now() >= GS->PhaseEndTime;

	switch (GS->Phase)
	{
	case EPABPhase::Countdown:
		if (bTimeUp)
		{
			BeginPlaying();
		}
		break;
	case EPABPhase::RoundEnd:
		if (bTimeUp)
		{
			const APABPlayerState* W = GS->RoundWinner;
			if (W && W->RoundWins >= GS->RoundsToWin)
			{
				SetPhase(EPABPhase::MatchEnd, T->MatchEndTime);
			}
			else
			{
				TravelToNextArena();
			}
		}
		break;
	case EPABPhase::MatchEnd:
		if (bTimeUp)
		{
			UPABGameInstance* GI = GetPABGameInstance();
			if (GI && GI->bFromLobby)
			{
				GI->bMatchInProgress = false;
				GI->RoundIndex = 0;
				SetPhase(EPABPhase::Countdown, 0.f); // freeze while traveling
				GetWorld()->ServerTravel(UPABGameInstance::LobbyMap + TEXT("?listen"), false);
			}
			else
			{
				ReturnToLobby();
			}
		}
		break;
	default:
		break;
	}
}

void APABGameMode::AssignColor(APABPlayerState* PS)
{
	if (!PS)
	{
		return;
	}
	TSet<int32> Used;
	for (APlayerState* Other : GameState->PlayerArray)
	{
		if (const APABPlayerState* P = Cast<APABPlayerState>(Other); P && P != PS)
		{
			Used.Add(P->ColorIndex);
		}
	}
	for (int32 i = 0; i < PAB::NumHouses; ++i)
	{
		if (!Used.Contains(i))
		{
			PS->ColorIndex = i;
			return;
		}
	}
	PS->ColorIndex = GameState->PlayerArray.Num() % PAB::NumHouses;
}

void APABGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	APABPlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<APABPlayerState>() : nullptr;
	if (PS)
	{
		AssignColor(PS);
		PS->bIsHost = NewPlayer->IsLocalController();
		const EPABPhase Phase = GetPABGameState()->Phase;
		PS->Lives = (Phase == EPABPhase::Lobby || Phase == EPABPhase::Countdown) ? GetLivesPerRound() : 0;
	}
}

void APABGameMode::HandleSeamlessTravelPlayer(AController*& C)
{
	Super::HandleSeamlessTravelPlayer(C);
	UPABGameInstance* GI = GetPABGameInstance();
	if (APABPlayerState* PS = C ? C->GetPlayerState<APABPlayerState>() : nullptr)
	{
		if (GI && GI->bMatchInProgress)
		{
			PS->Lives = GetLivesPerRound();
		}
	}
}

void APABGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]() { CheckRoundEnd(); }), 0.1f, false);
}

void APABGameMode::RestartPlayer(AController* NewPlayer)
{
	Super::RestartPlayer(NewPlayer);
	APABRider* Rider = NewPlayer ? Cast<APABRider>(NewPlayer->GetPawn()) : nullptr;
	const APABPlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<APABPlayerState>() : nullptr;
	if (Rider && PS && PS->Lives <= 0 && GetPABGameState()->Phase != EPABPhase::Lobby)
	{
		Rider->SetDead(true); // joined mid-round: spectate until the next round
	}
}

AActor* APABGameMode::PickSpawn(const AController* For) const
{
	TArray<APlayerStart*> Starts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
	}
	if (Starts.Num() == 0)
	{
		return nullptr;
	}
	const APawn* OwnPawn = For ? For->GetPawn() : nullptr;
	AActor* Best = nullptr;
	float BestScore = -1.f;
	for (APlayerStart* Start : Starts)
	{
		float Closest = 100000.f;
		for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
		{
			if (*It == OwnPawn || It->IsDead())
			{
				continue;
			}
			Closest = FMath::Min(Closest, FVector::Dist2D(It->GetActorLocation(), Start->GetActorLocation()));
		}
		const float Score = Closest + FMath::FRandRange(0.f, 250.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Start;
		}
	}
	return Best;
}

AActor* APABGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (AActor* Start = PickSpawn(Player))
	{
		return Start;
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void APABGameMode::RespawnRider(APABRider* Rider)
{
	if (!Rider || !Rider->IsDead())
	{
		return;
	}
	const APABGameState* GS = GetPABGameState();
	const APABPlayerState* PS = Rider->GetPABPlayerState();
	if (GS->Phase != EPABPhase::Lobby && PS && PS->Lives <= 0)
	{
		return;
	}
	const AActor* Start = PickSpawn(Rider->GetController());
	FTransform SpawnTransform = Start ? Start->GetActorTransform() : FTransform(FVector(0, 0, 130));
	Rider->Respawn(SpawnTransform);
}

void APABGameMode::RespawnEveryone()
{
	// Spread the riders over distinct starts.
	TArray<APlayerStart*> Starts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
	}
	int32 Index = 0;
	for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
	{
		APABRider* Rider = *It;
		if (!Rider->GetController())
		{
			continue;
		}
		FTransform SpawnTransform(FVector(0, 0, 130));
		if (Starts.Num() > 0)
		{
			SpawnTransform = Starts[Index % Starts.Num()]->GetActorTransform();
		}
		Index++;
		Rider->SetDead(true);
		Rider->Respawn(SpawnTransform);
	}
}

void APABGameMode::ResetBarrels()
{
	for (TActorIterator<APABBurningBarrel> It(GetWorld()); It; ++It)
	{
		It->ResetBarrel();
	}
}

void APABGameMode::RequestStartMatch(APlayerController* Requestor)
{
	APABGameState* GS = GetPABGameState();
	if (!Requestor || !Requestor->IsLocalController() || GS->Phase != EPABPhase::Lobby)
	{
		return; // only the host may start
	}
	UPABGameInstance* GI = GetPABGameInstance();
	if (GI)
	{
		GI->bMatchInProgress = true;
		GI->RoundIndex = 0;
	}
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			P->ResetMatchStats();
		}
	}
	StartRoundHere();
}

void APABGameMode::RequestLobbyGadget(APlayerController* Requestor, EPABGadget Gadget)
{
	APABGameState* GS = GetPABGameState();
	if (Requestor && Requestor->IsLocalController() && GS->Phase == EPABPhase::Lobby && Gadget != EPABGadget::MAX)
	{
		GS->CurrentGadget = Gadget;
		if (UPABGameInstance* GI = GetPABGameInstance())
		{
			GI->LobbyGadget = Gadget;
		}
	}
}

void APABGameMode::StartRoundHere()
{
	APABGameState* GS = GetPABGameState();
	const UPABGameInstance* GI = GetPABGameInstance();
	const UPABTuning* T = UPABTuning::Get();
	const int32 RoundIndex = GI ? GI->RoundIndex : 0;
	GS->RoundNumber = RoundIndex + 1;
	GS->CurrentGadget = GadgetForRound(RoundIndex);
	GS->RoundWinner = nullptr;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			P->Lives = GetLivesPerRound();
		}
	}
	ResetBarrels();
	RespawnEveryone();
	SetPhase(EPABPhase::Countdown, T->CountdownTime);
}

void APABGameMode::BeginPlaying()
{
	APABGameState* GS = GetPABGameState();
	GS->PlayStartTime = Now();
	SetPhase(EPABPhase::Playing, 0.f);
	// Anyone who died during the countdown comes back immediately.
	for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
	{
		RespawnRider(*It);
	}
}

void APABGameMode::KillRider(APABRider* Victim, APABPlayerState* Killer, EPABDeathCause Cause)
{
	APABGameState* GS = GetPABGameState();
	if (!Victim || Victim->IsDead() || GS->Phase == EPABPhase::Countdown || GS->Phase == EPABPhase::MatchEnd)
	{
		return;
	}
	if (Cause != EPABDeathCause::OutOfBounds && Victim->IsInvulnerable())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("PAB Kill %s cause=%d at %s"), *Victim->GetName(), static_cast<int32>(Cause), *Victim->GetActorLocation().ToCompactString());
	Victim->MulticastPoof(Victim->GetActorLocation());
	Victim->SetDead(true);

	APABPlayerState* PS = Victim->GetPABPlayerState();
	if (!Killer)
	{
		Killer = Victim->GetRecentAttacker();
	}
	const bool bCounts = GS->Phase == EPABPhase::Playing;
	if (bCounts)
	{
		if (Killer && Killer != PS)
		{
			Killer->Kills++;
		}
		if (PS)
		{
			PS->Deaths++;
			if (!Killer && Cause != EPABDeathCause::Lance)
			{
				PS->HazardDeaths++;
			}
			PS->Lives = FMath::Max(0, PS->Lives - 1);
		}
	}

	if (!bCounts || !PS || PS->Lives > 0)
	{
		TWeakObjectPtr<APABRider> WeakRider(Victim);
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, WeakRider]()
		{
			if (WeakRider.IsValid())
			{
				RespawnRider(WeakRider.Get());
			}
		}), UPABTuning::Get()->RespawnDelay, false);
	}

	CheckRoundEnd();
}

void APABGameMode::CheckRoundEnd()
{
	APABGameState* GS = GetPABGameState();
	if (!GS || GS->Phase != EPABPhase::Playing || bRoundResolved)
	{
		return;
	}
	int32 NumPlayers = 0;
	TArray<APABPlayerState*> Alive;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			NumPlayers++;
			if (P->Lives > 0)
			{
				Alive.Add(P);
			}
		}
	}
	if ((NumPlayers >= 2 && Alive.Num() <= 1) || (NumPlayers <= 1 && Alive.Num() == 0))
	{
		EndRound(Alive.Num() == 1 ? Alive[0] : nullptr);
	}
}

void APABGameMode::EndRound(APABPlayerState* Winner)
{
	bRoundResolved = true;
	APABGameState* GS = GetPABGameState();
	GS->RoundWinner = Winner;
	if (Winner)
	{
		Winner->RoundWins++;
	}
	SetPhase(EPABPhase::RoundEnd, UPABTuning::Get()->RoundEndTime);
}

void APABGameMode::TravelToNextArena()
{
	UPABGameInstance* GI = GetPABGameInstance();
	if (GI)
	{
		GI->RoundIndex++;
	}
	FString Next;
	if (GI && GI->bFromLobby)
	{
		Next = GI->GetArenaMapForRound(GI->RoundIndex);
	}
	else
	{
		const FString Current = GetWorld()->GetMapName();
		Next = Current.Contains(TEXT("Greenhouse")) ? UPABGameInstance::SecondArenaMap : UPABGameInstance::FirstArenaMap;
	}
	// Keep the countdown phase alive while traveling so nothing happens in between.
	SetPhase(EPABPhase::Countdown, 0.f);
	GetWorld()->ServerTravel(Next + TEXT("?listen"), false);
}

void APABGameMode::ReturnToLobby()
{
	APABGameState* GS = GetPABGameState();
	if (UPABGameInstance* GI = GetPABGameInstance())
	{
		GI->bMatchInProgress = false;
		GI->RoundIndex = 0;
		GS->CurrentGadget = GI->LobbyGadget;
	}
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			P->ResetMatchStats();
			P->Lives = GetLivesPerRound();
		}
	}
	GS->RoundWinner = nullptr;
	GS->RoundNumber = 0;
	SetPhase(EPABPhase::Lobby, 0.f);
	ResetBarrels();
	RespawnEveryone();
}
