// Copyright Punch A Bunch.
#include "Player/PABPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Core/PABAssets.h"
#include "Core/PABGameInstance.h"
#include "Core/PABGameMode.h"
#include "Core/PABGameUserSettings.h"
#include "Core/PABGameState.h"
#include "Core/PABLoadingScreen.h"
#include "Core/PABPlayerState.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "FX/PABAudio.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Player/PABRider.h"
#include "UI/PABHUDWidget.h"

APABPlayerController::APABPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

APABRider* APABPlayerController::GetRider() const
{
	return Cast<APABRider>(GetPawn());
}

UInputAction* APABPlayerController::MakeAction(const TCHAR* Name)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = EInputActionValueType::Boolean;
	Actions.Add(Action);
	return Action;
}

void APABPlayerController::ApplyKeyBindings()
{
	if (!Mapping)
	{
		return;
	}
	Mapping->UnmapAll();
	const UPABGameUserSettings* Settings = UPABGameUserSettings::Get();
	TSet<FKey> Used;
	for (int32 i = 0; i < BindableActions.Num(); ++i)
	{
		const EPABKeyAction Action = static_cast<EPABKeyAction>(i);
		const FKey Key = Settings ? Settings->GetKey(Action) : UPABGameUserSettings::GetDefaultKey(Action);
		Mapping->MapKey(BindableActions[i], Key);
		Used.Add(Key);
	}
	// Fixed keys: Escape opens the menu, 1/2/3 try gadgets in the warm-up. P (menu), Up arrow and Left Shift stay
	// extra keys for the menu, flying and Spark Burst unless the player bound them to something else.
	Mapping->MapKey(MenuAction, EKeys::Escape);
	if (!Used.Contains(EKeys::P))
	{
		Mapping->MapKey(MenuAction, EKeys::P);
	}
	const FKey GadgetKeys[3] = { EKeys::One, EKeys::Two, EKeys::Three };
	for (int32 i = 0; i < 3; ++i)
	{
		Mapping->MapKey(GadgetActions[i], GadgetKeys[i]);
	}
	if (!Used.Contains(EKeys::Up))
	{
		Mapping->MapKey(BindableActions[static_cast<int32>(EPABKeyAction::Fly)], EKeys::Up);
	}
	if (!Used.Contains(EKeys::LeftShift))
	{
		Mapping->MapKey(BindableActions[static_cast<int32>(EPABKeyAction::SparkBurst)], EKeys::LeftShift);
	}
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = GetLocalPlayer() ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()) : nullptr)
	{
		Subsystem->RequestRebuildControlMappings();
	}
}

void APABPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	Mapping = NewObject<UInputMappingContext>(this, TEXT("PAB_Mapping"));
	Actions.Reset();
	UInputAction* Accel = MakeAction(TEXT("IA_Accelerate"));
	UInputAction* Boost = MakeAction(TEXT("IA_Boost"));
	UInputAction* Primary = MakeAction(TEXT("IA_Primary"));
	UInputAction* Secondary = MakeAction(TEXT("IA_Secondary"));
	UInputAction* Scores = MakeAction(TEXT("IA_Scores"));
	UInputAction* Start = MakeAction(TEXT("IA_Start"));
	UInputAction* Menu = MakeAction(TEXT("IA_Menu"));
	UInputAction* G1 = MakeAction(TEXT("IA_Gadget1"));
	UInputAction* G2 = MakeAction(TEXT("IA_Gadget2"));
	UInputAction* G3 = MakeAction(TEXT("IA_Gadget3"));
	// Same order as EPABKeyAction.
	BindableActions = { Accel, Boost, Primary, Secondary, Scores, Start };
	check(BindableActions.Num() == static_cast<int32>(EPABKeyAction::Count));
	MenuAction = Menu;
	GadgetActions[0] = G1;
	GadgetActions[1] = G2;
	GadgetActions[2] = G3;
	ApplyKeyBindings();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(Accel, ETriggerEvent::Started, this, &APABPlayerController::OnAccelStarted);
		EIC->BindAction(Accel, ETriggerEvent::Completed, this, &APABPlayerController::OnAccelCompleted);
		EIC->BindAction(Boost, ETriggerEvent::Started, this, &APABPlayerController::OnBoostStarted);
		EIC->BindAction(Boost, ETriggerEvent::Completed, this, &APABPlayerController::OnBoostCompleted);
		EIC->BindAction(Primary, ETriggerEvent::Started, this, &APABPlayerController::OnPrimaryStarted);
		EIC->BindAction(Primary, ETriggerEvent::Completed, this, &APABPlayerController::OnPrimaryCompleted);
		EIC->BindAction(Secondary, ETriggerEvent::Started, this, &APABPlayerController::OnSecondaryStarted);
		EIC->BindAction(Secondary, ETriggerEvent::Completed, this, &APABPlayerController::OnSecondaryCompleted);
		EIC->BindAction(Start, ETriggerEvent::Started, this, &APABPlayerController::OnStart);
		EIC->BindAction(Menu, ETriggerEvent::Started, this, &APABPlayerController::OnMenu);
		EIC->BindAction(Scores, ETriggerEvent::Started, this, &APABPlayerController::OnScoresStarted);
		EIC->BindAction(Scores, ETriggerEvent::Completed, this, &APABPlayerController::OnScoresCompleted);
		EIC->BindAction(G1, ETriggerEvent::Started, this, &APABPlayerController::OnGadget1);
		EIC->BindAction(G2, ETriggerEvent::Started, this, &APABPlayerController::OnGadget2);
		EIC->BindAction(G3, ETriggerEvent::Started, this, &APABPlayerController::OnGadget3);
	}
}

void APABPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}
	KeyBindingsHandle = UPABGameUserSettings::OnKeyBindingsChanged.AddUObject(this, &APABPlayerController::ApplyKeyBindings);
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(Mapping, 0);
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	EnsureHUD();
	// Music follows the game phase (APABGameState::OnRep_Phase).
}

void APABPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UPABGameUserSettings::OnKeyBindingsChanged.Remove(KeyBindingsHandle);
	// Viewport widgets outlive this controller on seamless travel (e.g. back to the lobby): take the HUD with us.
	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
		HUDWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void APABPlayerController::EnsureHUD()
{
	if (!IsLocalController())
	{
		return;
	}
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	if (!HUDWidget && Assets && Assets->HUDWidget)
	{
		HUDWidget = CreateWidget<UPABHUDWidget>(this, Assets->HUDWidget);
	}
	if (HUDWidget && !HUDWidget->IsInViewport())
	{
		HUDWidget->AddToViewport(0);
	}
}

void APABPlayerController::ServerSetName_Implementation(const FString& NewName)
{
	FString Clean = NewName.Left(16).TrimStartAndEnd();
	if (!Clean.IsEmpty() && PlayerState)
	{
		PlayerState->SetPlayerName(Clean);
	}
}

void APABPlayerController::ServerRequestStart_Implementation()
{
	if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
	{
		GM->RequestStartMatch(this);
	}
}

void APABPlayerController::ServerSetLobbyGadget_Implementation(EPABGadget Gadget)
{
	if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
	{
		GM->RequestLobbyGadget(this, Gadget);
	}
}

void APABPlayerController::ServerReturnToLobby_Implementation()
{
	if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
	{
		GM->RequestReturnToLobby(this);
	}
}

void APABPlayerController::ServerLoadingScreenDone_Implementation()
{
	if (APABGameMode* GM = GetWorld()->GetAuthGameMode<APABGameMode>())
	{
		GM->NotifyPlayerLoaded(this);
	}
}

void APABPlayerController::UpdateLoadingScreen()
{
	UWorld* World = GetWorld();
	if (!World || LoadedReportedWorld.Get() == World || World->IsInSeamlessTravel())
	{
		return;
	}
	// Set up for this map: the arena's game state (not the lobby's, while a swap is pending), our player
	// state, the HUD, and the rider (or a few seconds for one to arrive).
	const bool bReady = World->GetGameState<APABGameState>() && PlayerState && HUDWidget
		&& (GetPawn() || World->GetTimeSeconds() > 3.f);
	if (!bReady)
	{
		return;
	}
	UPABLoadingScreenSubsystem* Loading = UPABLoadingScreenSubsystem::Get(this);
	if (Loading)
	{
		Loading->NotifyWorldReady(World);
	}
	if (!Loading || !Loading->IsActive())
	{
		LoadedReportedWorld = World;
		ServerLoadingScreenDone();
	}
}

void APABPlayerController::OnPrimaryStarted()
{
	if (bMenuOpen) { return; }
	bPrimaryHeld = true;
	if (APABRider* R = GetRider()) { R->GadgetInput(true, true); }
}

void APABPlayerController::OnPrimaryCompleted()
{
	if (!bPrimaryHeld) { return; }
	bPrimaryHeld = false;
	if (APABRider* R = GetRider()) { R->GadgetInput(true, false); }
}

void APABPlayerController::OnSecondaryStarted()
{
	if (bMenuOpen) { return; }
	bSecondaryHeld = true;
	if (APABRider* R = GetRider()) { R->GadgetInput(false, true); }
}

void APABPlayerController::OnSecondaryCompleted()
{
	if (!bSecondaryHeld) { return; }
	bSecondaryHeld = false;
	if (APABRider* R = GetRider()) { R->GadgetInput(false, false); }
}

void APABPlayerController::OnStart()
{
	ServerRequestStart();
}

void APABPlayerController::OnMenu()
{
	SetMenuOpen(!bMenuOpen);
}

void APABPlayerController::SetMenuOpen(bool bOpen)
{
	bMenuOpen = bOpen;
	if (bOpen)
	{
		bAccelHeld = bBoostHeld = false;
		OnPrimaryCompleted();
		OnSecondaryCompleted();
	}
}

void APABPlayerController::LeaveGame()
{
	if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
	{
		GI->LeaveToMenu();
	}
}

void APABPlayerController::PushRiderInputs()
{
	if (APABRider* R = GetRider())
	{
		R->SetThrottle(bAccelHeld && !bMenuOpen);
		R->SetBoost(bBoostHeld && !bMenuOpen);
	}
}

void APABPlayerController::UpdateSteering()
{
	APABRider* R = GetRider();
	if (!R || bMenuOpen || R->IsDead())
	{
		return;
	}
	FVector WorldLoc, WorldDir;
	if (!DeprojectMousePositionToWorld(WorldLoc, WorldDir) || FMath::Abs(WorldDir.Z) < KINDA_SMALL_NUMBER)
	{
		return;
	}
	const FVector PawnLoc = R->GetActorLocation();
	const float T = (PawnLoc.Z - WorldLoc.Z) / WorldDir.Z;
	if (T <= 0.f)
	{
		return;
	}
	const FVector Cursor = WorldLoc + WorldDir * T;
	const FVector To = Cursor - PawnLoc;
	if (To.Size2D() > 60.f)
	{
		SetControlRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
	}
}

void APABPlayerController::UpdateSpectating()
{
	APABRider* R = GetRider();
	const APABPlayerState* PS = GetPlayerState<APABPlayerState>();
	const APABGameState* GS = GetWorld()->GetGameState<APABGameState>();
	const bool bEliminated = R && R->IsDead() && PS && PS->Lives <= 0 && GS && GS->Phase != EPABPhase::Lobby;
	if (bEliminated)
	{
		APABRider* Current = Cast<APABRider>(SpectateTarget.Get());
		if (!Current || Current->IsDead())
		{
			for (TActorIterator<APABRider> It(GetWorld()); It; ++It)
			{
				if (*It != R && It->IsAlive())
				{
					SpectateTarget = *It;
					SetViewTargetWithBlend(*It, 0.6f, VTBlend_EaseInOut, 2.f);
					break;
				}
			}
		}
	}
	else if (R && GetViewTarget() != R)
	{
		SpectateTarget.Reset();
		SetViewTargetWithBlend(R, 0.3f);
	}
}

void APABPlayerController::PlayerTick(float DeltaTime)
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
	EnsureHUD();
	UpdateLoadingScreen();
	UpdateSteering();
	PushRiderInputs();
	UpdateSpectating();
	if (HUDWidget)
	{
		HUDWidget->UpdateHUD(DeltaTime);
	}
}
