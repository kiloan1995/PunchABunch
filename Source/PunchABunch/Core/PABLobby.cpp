// Copyright Punch A Bunch.
#include "Core/PABLobby.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/PABAssets.h"
#include "Core/PABGameInstance.h"
#include "Core/PABLoadingScreen.h"
#include "Core/PABPlayerState.h"
#include "Core/PABTuning.h"
#include "EngineUtils.h"
#include "FX/PABMusic.h"
#include "Net/UnrealNetwork.h"
#include "UI/PABLobbyWidget.h"
#include "UI/PABMenuSubsystem.h"

// ============================================================================ Game mode

APABLobbyGameMode::APABLobbyGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = APABLobbyPlayerController::StaticClass();
	PlayerStateClass = APABPlayerState::StaticClass();
	GameStateClass = APABLobbyGameState::StaticClass();
	bStartPlayersAsSpectators = true;
	bUseSeamlessTravel = true;
	PrimaryActorTick.bCanEverTick = true;
}

void APABLobbyGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Test helper: -PABAutoStart starts as soon as 2+ wizards are in and everyone is ready.
	static const bool bAutoStart = FParse::Param(FCommandLine::Get(), TEXT("PABAutoStart"));
	static bool bAutoStarted = false;
	if (bAutoStart && !bAutoStarted && GameState->PlayerArray.Num() >= 2 && AreAllGuestsReady())
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PC = It->Get(); PC && PC->IsLocalController())
			{
				bAutoStarted = true;
				StartMatch(PC);
				break;
			}
		}
	}
}

void APABLobbyGameMode::BeginPlay()
{
	Super::BeginPlay();
	APABLobbyGameState* GS = GetGameState<APABLobbyGameState>();
	if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
	{
		GI->bMatchInProgress = false;
		GI->bFromLobby = false;
		GI->RoundIndex = 0;
		GS->Settings = GI->MatchSettings;
	}
}

bool APABLobbyGameMode::IsColorTaken(int32 Index, const APABPlayerState* Except) const
{
	for (APlayerState* PS : GameState->PlayerArray)
	{
		const APABPlayerState* P = Cast<APABPlayerState>(PS);
		if (P && P != Except && P->ColorIndex == Index)
		{
			return true;
		}
	}
	return false;
}

void APABLobbyGameMode::GenericPlayerInitialization(AController* C)
{
	Super::GenericPlayerInitialization(C);
	APlayerController* PC = Cast<APlayerController>(C);
	APABPlayerState* PS = C ? C->GetPlayerState<APABPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	PS->bIsHost = PC && PC->IsLocalController();
	PS->bReady = false;
	PS->Lives = UPABTuning::Get()->LivesPerRound;
	if (IsColorTaken(PS->ColorIndex, PS))
	{
		for (int32 i = 0; i < PAB::NumHouses; ++i)
		{
			if (!IsColorTaken(i, PS))
			{
				PS->ColorIndex = i;
				break;
			}
		}
	}
}

void APABLobbyGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	UPABGameInstance::CheckJoinVersion(Options, ErrorMessage);
}

void APABLobbyGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
}

void APABLobbyGameMode::SetReady(APlayerController* PC, bool bReady)
{
	if (APABPlayerState* PS = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr)
	{
		PS->bReady = bReady;
	}
}

void APABLobbyGameMode::CycleColor(APlayerController* PC, int32 Dir)
{
	APABPlayerState* PS = PC ? PC->GetPlayerState<APABPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}
	const int32 Step = Dir >= 0 ? 1 : -1;
	int32 Index = PS->ColorIndex;
	for (int32 i = 0; i < PAB::NumHouses; ++i)
	{
		Index = (Index + Step + PAB::NumHouses) % PAB::NumHouses;
		if (!IsColorTaken(Index, PS))
		{
			PS->ColorIndex = Index;
			return;
		}
	}
}

void APABLobbyGameMode::ChangeSetting(APlayerController* PC, EPABLobbySetting Setting, int32 Dir)
{
	APABLobbyGameState* GS = GetGameState<APABLobbyGameState>();
	if (!PC || !PC->IsLocalController() || GS->bStarting)
	{
		return; // host only
	}
	FPABMatchSettings& S = GS->Settings;
	switch (Setting)
	{
	case EPABLobbySetting::Lives:
		S.LivesPerRound = FMath::Clamp(S.LivesPerRound + Dir, 1, 5);
		break;
	case EPABLobbySetting::Speed:
	{
		const TArray<float>& Options = PAB::GetSpeedOptions();
		const int32 Index = FMath::Clamp(PAB::GetSpeedOptionIndex(S.SpeedMultiplier) + Dir, 0, Options.Num() - 1);
		S.SpeedMultiplier = Options[Index];
		break;
	}
	case EPABLobbySetting::Arena:
	{
		// Slot 0 = random order, slot i = arena i-1 on repeat.
		const int32 Count = PAB::GetArenas().Num() + 1;
		const int32 Slot = (S.ArenaIndex + 1 + (Dir >= 0 ? 1 : -1) + Count) % Count;
		S.ArenaIndex = Slot - 1;
		break;
	}
	}
	if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
	{
		GI->MatchSettings = S;
	}
}

bool APABLobbyGameMode::AreAllGuestsReady() const
{
	for (APlayerState* PS : GameState->PlayerArray)
	{
		const APABPlayerState* P = Cast<APABPlayerState>(PS);
		if (P && !P->bIsHost && !P->bReady)
		{
			return false;
		}
	}
	return true;
}

void APABLobbyGameMode::StartMatch(APlayerController* PC)
{
	APABLobbyGameState* GS = GetGameState<APABLobbyGameState>();
	if (!PC || !PC->IsLocalController() || GS->bStarting || !AreAllGuestsReady())
	{
		return;
	}
	UPABGameInstance* GI = GetGameInstance<UPABGameInstance>();
	if (!GI)
	{
		return;
	}
	GS->bStarting = true;
	GI->MatchSettings = GS->Settings;
	GI->bMatchInProgress = true;
	GI->bFromLobby = true;
	GI->RoundIndex = 0;
	GI->BuildArenaOrder();
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			P->ResetMatchStats();
			P->Lives = GS->Settings.LivesPerRound;
		}
	}
	GetWorld()->ServerTravel(GI->GetArenaMapForRound(0) + TEXT("?listen"), false);
}

// ============================================================================ Game state

void APABLobbyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABLobbyGameState, Settings);
	DOREPLIFETIME(APABLobbyGameState, bStarting);
}

// ============================================================================ Player controller

APABLobbyPlayerController::APABLobbyPlayerController()
{
	bShowMouseCursor = true;
	bAutoManageActiveCameraTarget = false;
}

void APABLobbyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
	{
		UCameraComponent* Cam = It->GetCameraComponent();
		Cam->bOverrideAspectRatioAxisConstraint = true;
		Cam->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
		Cam->SetConstraintAspectRatio(false);
		Cam->SetAspectRatio(16.0f / 9.0f);
		SetViewTarget(*It);
		break;
	}
	if (UPABMusicSubsystem* Music = UPABMusicSubsystem::Get(this))
	{
		Music->SetBaseMood(EPABMusicMood::Calm);
	}
	FInputModeUIOnly Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	// The lobby screen opens in PlayerTick, once the player state says whether we are the host.
}

void APABLobbyPlayerController::OpenLobbyScreen()
{
	const APABPlayerState* PS = GetPlayerState<APABPlayerState>();
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	UPABMenuSubsystem* Menus = UPABMenuSubsystem::Get(this);
	if (!PS || !Assets || !Menus)
	{
		return;
	}
	Widget = Cast<UPABLobbyWidget>(Menus->OpenRootMenu(PS->bIsHost ? Assets->LobbyHostWidget : Assets->LobbyClientWidget));
}

void APABLobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Viewport widgets outlive this controller on seamless travel into the arena.
	if (UPABMenuSubsystem* Menus = UPABMenuSubsystem::Get(this))
	{
		Menus->RemoveMenusOf(this);
	}
	Widget = nullptr;
	Super::EndPlay(EndPlayReason);
}

void APABLobbyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsLocalController())
	{
		return;
	}
	if (!bNameSent && PlayerState)
	{
		bNameSent = true;
		if (const UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
		{
			ServerSetName(GI->PlayerName);
		}
	}
	// Test helper: -PABAutoReady marks this guest ready automatically.
	if (!bAutoReadySent && FParse::Param(FCommandLine::Get(), TEXT("PABAutoReady")))
	{
		const APABPlayerState* PS = GetPlayerState<APABPlayerState>();
		if (PS && !PS->bIsHost && !PS->bReady)
		{
			bAutoReadySent = true;
			ServerSetReady(true);
		}
	}
	if (!Widget)
	{
		OpenLobbyScreen();
	}
	if (Widget)
	{
		Widget->UpdateLobby();
	}
	// Back from the arena: the loading screen ends once the lobby screen is up (not while the arena's
	// controller is still here waiting to be swapped for this one).
	if (Widget && PlayerState && GetWorld()->GetGameState<APABLobbyGameState>())
	{
		if (UPABLoadingScreenSubsystem* Loading = UPABLoadingScreenSubsystem::Get(this))
		{
			Loading->NotifyWorldReady(GetWorld());
		}
	}
}

void APABLobbyPlayerController::ServerSetName_Implementation(const FString& NewName)
{
	const FString Clean = NewName.Left(16).TrimStartAndEnd();
	if (!Clean.IsEmpty() && PlayerState)
	{
		PlayerState->SetPlayerName(Clean);
	}
}

void APABLobbyPlayerController::ServerSetReady_Implementation(bool bNewReady)
{
	if (APABLobbyGameMode* GM = GetWorld()->GetAuthGameMode<APABLobbyGameMode>())
	{
		GM->SetReady(this, bNewReady);
	}
}

void APABLobbyPlayerController::ServerCycleColor_Implementation(int32 Dir)
{
	if (APABLobbyGameMode* GM = GetWorld()->GetAuthGameMode<APABLobbyGameMode>())
	{
		GM->CycleColor(this, Dir);
	}
}

void APABLobbyPlayerController::ServerChangeSetting_Implementation(EPABLobbySetting Setting, int32 Dir)
{
	if (APABLobbyGameMode* GM = GetWorld()->GetAuthGameMode<APABLobbyGameMode>())
	{
		GM->ChangeSetting(this, Setting, Dir);
	}
}

void APABLobbyPlayerController::ServerStartMatch_Implementation()
{
	if (APABLobbyGameMode* GM = GetWorld()->GetAuthGameMode<APABLobbyGameMode>())
	{
		GM->StartMatch(this);
	}
}

void APABLobbyPlayerController::LeaveLobby()
{
	if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
	{
		GI->LeaveToMenu();
	}
}
