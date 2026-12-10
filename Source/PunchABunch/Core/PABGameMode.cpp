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
#include "HAL/IConsoleManager.h"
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

FString APABGameMode::GetCurrentMapPath() const
{
	return UWorld::RemovePIEPrefix(GetWorld()->GetPackage()->GetName());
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
	GS->TotalRounds = FMath::Max(1, GI ? GI->MatchSettings.Rounds : T->TournamentRounds);
	GS->LivesPerRound = GetLivesPerRound();
	GS->SpeedMultiplier = GI ? FMath::Clamp(GI->MatchSettings.SpeedMultiplier, 0.25f, 3.f) : 1.f;
	const FString RegistryName = PAB::GetArenaNameForMap(GetCurrentMapPath());
	GS->ArenaName = Island && !Island->ArenaName.IsEmpty() ? Island->ArenaName : (RegistryName.IsEmpty() ? TEXT("Arena") : RegistryName);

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
		// Countdown without an end time: it starts once every player's loading screen is gone (Tick).
		bWaitingForPlayers = true;
		WaitForPlayersStart = Now();
		SetPhase(EPABPhase::Countdown, 0.f);
	}
	else
	{
		GS->CurrentGadget = GI ? GI->LobbyGadget : EPABGadget::Lance;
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

void APABGameMode::NotifyPlayerLoaded(APlayerController* Player)
{
	if (Player)
	{
		LoadedPlayers.Add(Player);
	}
}

bool APABGameMode::AreAllPlayersLoaded() const
{
	int32 Players = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}
		// A lobby controller here belongs to a client still on its way (swapped for ours when it arrives).
		if (!Cast<APABPlayerController>(PC) || !LoadedPlayers.Contains(PC))
		{
			return false;
		}
		Players++;
	}
	return Players > 0;
}

void APABGameMode::StartCountdownAfterLoading()
{
	bWaitingForPlayers = false;
	const float Waited = Now() - WaitForPlayersStart;
	if (AreAllPlayersLoaded())
	{
		UE_LOG(LogTemp, Log, TEXT("PAB: every player loaded after %.1f s, starting the countdown"), Waited);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("PAB: starting the countdown after %.1f s without every player loaded"), Waited);
	}
	// The round title shows for 2 s before the numbers (UPABHUDWidget).
	SetPhase(EPABPhase::Countdown, UPABTuning::Get()->CountdownTime + 2.f);
}

void APABGameMode::SetPhase(EPABPhase NewPhase, float Duration)
{
	APABGameState* GS = GetPABGameState();
	GS->Phase = NewPhase;
	GS->PhaseEndTime = Duration > 0.f ? Now() + Duration : 0.f;
	bRoundResolved = NewPhase != EPABPhase::Playing && NewPhase != EPABPhase::Countdown;
	GS->OnRep_Phase(); // the listen server's own player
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
		if (bWaitingForPlayers)
		{
			if (AreAllPlayersLoaded() || Now() - WaitForPlayersStart >= T->LoadingWaitTimeout)
			{
				StartCountdownAfterLoading();
			}
		}
		else if (bTimeUp)
		{
			BeginPlaying();
		}
		break;
	case EPABPhase::RoundEnd:
		if (bTimeUp)
		{
			if (GS->IsLastRound())
			{
				EndMatch();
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
			FinishMatch();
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

void APABGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	UPABGameInstance::CheckJoinVersion(Options, ErrorMessage);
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
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]() { ResolveEliminations(); }), 0.1f, false);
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
		GI->BuildArenaOrder(GetCurrentMapPath());
	}
	GS->Champion = nullptr;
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

void APABGameMode::RequestReturnToLobby(APlayerController* Requestor)
{
	if (Requestor && Requestor->IsLocalController() && GetPABGameState()->Phase == EPABPhase::MatchEnd)
	{
		FinishMatch();
	}
}

void APABGameMode::DebugEndRound()
{
	APABGameState* GS = GetPABGameState();
	if (!GS || GS->Phase != EPABPhase::Playing || bRoundResolved)
	{
		return;
	}
	ResolveEliminations();
	if (bRoundResolved)
	{
		return;
	}
	APABPlayerState* Winner = nullptr;
	for (APlayerState* PS : GS->PlayerArray)
	{
		APABPlayerState* P = Cast<APABPlayerState>(PS);
		if (P && P->bInRound && P->Lives > 0 && (!Winner || P->Lives > Winner->Lives))
		{
			Winner = P;
		}
	}
	for (APlayerState* PS : GS->PlayerArray)
	{
		APABPlayerState* P = Cast<APABPlayerState>(PS);
		if (P && P != Winner && P->bInRound && P->RoundPlace == 0)
		{
			P->RoundPlace = 2;
		}
	}
	EndRound(Winner);
}

void APABGameMode::FinishMatch()
{
	if (bFinishingMatch)
	{
		return;
	}
	UPABGameInstance* GI = GetPABGameInstance();
	if (GI && GI->bFromLobby)
	{
		bFinishingMatch = true;
		GI->bMatchInProgress = false;
		GI->RoundIndex = 0;
		SetPhase(EPABPhase::MatchEnd, 0.f); // hold the final scoreboard (and calm music) while traveling
		GetWorld()->ServerTravel(UPABGameInstance::GetLobbyMap() + TEXT("?listen"), false);
	}
	else
	{
		ReturnToLobby();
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
			P->ResetRoundStats();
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
	PendingEliminated.Reset();
	// Test helper: -PABAutoEndRound=N ends every round N seconds after it starts.
	float AutoEnd = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("PABAutoEndRound="), AutoEnd) && AutoEnd > 0.f)
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]() { DebugEndRound(); }), AutoEnd, false);
	}
	// Everyone flying now takes part in the round; late joiners (no lives) sit it out.
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			P->ResetRoundStats();
			P->bInRound = P->Lives > 0;
		}
	}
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
			Killer->RoundKills++;
		}
		if (PS)
		{
			PS->Deaths++;
			if (!Killer && Cause != EPABDeathCause::Lance)
			{
				PS->HazardDeaths++;
			}
			PS->Lives = FMath::Max(0, PS->Lives - 1);
			if (PS->Lives <= 0 && PS->bInRound)
			{
				PendingEliminated.AddUnique(PS);
			}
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

	// Resolve on the next tick so riders caught in the same blast share their place.
	QueueResolveEliminations();
}

void APABGameMode::QueueResolveEliminations()
{
	if (!bResolveQueued)
	{
		bResolveQueued = true;
		GetWorldTimerManager().SetTimerForNextTick(this, &APABGameMode::ResolveEliminations);
	}
}

void APABGameMode::ResolveEliminations()
{
	bResolveQueued = false;
	APABGameState* GS = GetPABGameState();
	if (!GS)
	{
		return;
	}
	if (GS->Phase == EPABPhase::Playing && PendingEliminated.Num() > 0)
	{
		int32 StillFlying = 0;
		for (APlayerState* PS : GS->PlayerArray)
		{
			const APABPlayerState* P = Cast<APABPlayerState>(PS);
			if (P && P->bInRound && P->Lives > 0)
			{
				StillFlying++;
			}
		}
		// Out together = same place, the best one still available (e.g. last two out at once both finish 1st).
		for (const TWeakObjectPtr<APABPlayerState>& Weak : PendingEliminated)
		{
			if (APABPlayerState* P = Weak.Get(); P && P->RoundPlace == 0)
			{
				P->RoundPlace = StillFlying + 1;
			}
		}
	}
	PendingEliminated.Reset();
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
	const UPABTuning* T = UPABTuning::Get();
	if (Winner && Winner->RoundPlace == 0)
	{
		Winner->RoundPlace = 1;
		Winner->bInRound = true;
	}
	int32 NumFirst = 0;
	APABPlayerState* First = nullptr;
	for (APlayerState* PS : GS->PlayerArray)
	{
		APABPlayerState* P = Cast<APABPlayerState>(PS);
		if (!P || !P->bInRound || P->RoundPlace <= 0)
		{
			continue;
		}
		P->RoundPoints = T->GetPlacementPoints(P->RoundPlace);
		P->TotalPoints += P->RoundPoints;
		if (P->RoundPlace == 1)
		{
			P->RoundWins++;
			First = P;
			NumFirst++;
		}
	}
	GS->RoundWinner = NumFirst == 1 ? First : nullptr;
	SetPhase(EPABPhase::RoundEnd, T->RoundEndTime);
}

void APABGameMode::EndMatch()
{
	APABGameState* GS = GetPABGameState();
	TArray<APABPlayerState*> Standings;
	GS->GetStandings(Standings);
	GS->Champion = Standings.Num() > 0 ? Standings[0] : nullptr;
	SetPhase(EPABPhase::MatchEnd, UPABTuning::Get()->MatchEndTime);
}

void APABGameMode::TravelToNextArena()
{
	UPABGameInstance* GI = GetPABGameInstance();
	if (GI)
	{
		GI->RoundIndex++;
	}
	const FString Next = GI ? GI->GetArenaMapForRound(GI->RoundIndex) : GetCurrentMapPath();
	// Hold the round-end scoreboard (no scoring, calm music) while traveling.
	SetPhase(EPABPhase::RoundEnd, 0.f);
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
	GS->Champion = nullptr;
	GS->RoundNumber = 0;
	SetPhase(EPABPhase::Lobby, 0.f);
	ResetBarrels();
	RespawnEveryone();
}

static FAutoConsoleCommandWithWorld GPABEndRoundCmd(
	TEXT("pab.EndRound"),
	TEXT("Server: ends the running round now (test helper)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (APABGameMode* GM = World ? World->GetAuthGameMode<APABGameMode>() : nullptr)
		{
			GM->DebugEndRound();
		}
	}));

// Dev helper: logs a top-down text map of where riders count as over the arena (ArenaFloor trace, same as the
// out-of-bounds check). '#' = arena, '.' = off the arena (death timer runs), 'S' = player start. Arg: cell size in cm.
static FAutoConsoleCommandWithWorldAndArgs GPABArenaMapCmd(
	TEXT("pab.ArenaMap"),
	TEXT("Logs a text map of the arena floor ('#' safe, '.' off the arena, 'S' spawn). Arg: cell size cm (default 100)."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World)
		{
			return;
		}
		const float Cell = Args.Num() > 0 ? FMath::Max(25.f, FCString::Atof(*Args[0])) : 100.f;
		const float Z = UPABTuning::Get()->HoverHeight;
		TArray<FVector2D> Starts;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			Starts.Add(FVector2D(It->GetActorLocation()));
		}
		// Bounds: everything that blocks the ArenaFloor channel lies inside this box.
		const float Extent = 3000.f;
		int32 Safe = 0, Total = 0;
		UE_LOG(LogTemp, Display, TEXT("PAB ArenaMap %s, cell %.0f cm, x -> right, y -> down"), *World->GetMapName(), Cell);
		for (float Y = -Extent; Y <= Extent; Y += Cell)
		{
			FString Row;
			for (float X = -Extent; X <= Extent; X += Cell)
			{
				FHitResult Hit;
				const FVector Start(X, Y, Z);
				const bool bFloor = World->LineTraceSingleByChannel(Hit, Start, Start - FVector(0, 0, 5000.f), ECC_ArenaFloor, FCollisionQueryParams(SCENE_QUERY_STAT(PABArenaMap), false));
				bool bStart = false;
				for (const FVector2D& S : Starts)
				{
					bStart |= FMath::Abs(S.X - X) <= Cell * 0.5f && FMath::Abs(S.Y - Y) <= Cell * 0.5f;
				}
				Row += bStart ? TEXT("S") : (bFloor ? TEXT("#") : TEXT("."));
				Safe += bFloor ? 1 : 0;
				Total++;
			}
			UE_LOG(LogTemp, Display, TEXT("PAB ArenaMap %6.0f %s"), Y, *Row);
		}
		UE_LOG(LogTemp, Display, TEXT("PAB ArenaMap: %d of %d cells over the arena, %d player starts"), Safe, Total, Starts.Num());
	}));
