// Copyright Punch A Bunch.
#include "Core/PABMenuGameMode.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/PABAssets.h"
#include "Core/PABGameInstance.h"
#include "Core/PABLoadingScreen.h"
#include "EngineUtils.h"
#include "FX/PABMusic.h"
#include "UI/PABMainMenuWidget.h"
#include "UI/PABMenuSubsystem.h"

APABMenuGameMode::APABMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = APABMenuPlayerController::StaticClass();
	bStartPlayersAsSpectators = true;
}

APABMenuPlayerController::APABMenuPlayerController()
{
	bShowMouseCursor = true;
	bAutoManageActiveCameraTarget = false; // keep the background camera, not the spectator pawn
}

void APABMenuPlayerController::BeginPlay()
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
	// A travel that failed lands here: don't leave its loading screen up.
	if (UPABLoadingScreenSubsystem* Loading = UPABLoadingScreenSubsystem::Get(this))
	{
		Loading->NotifyWorldReady(GetWorld());
	}
	if (UPABMusicSubsystem* Music = UPABMusicSubsystem::Get(this))
	{
		Music->SetBaseMood(EPABMusicMood::Calm);
	}
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	UPABMenuSubsystem* Menus = UPABMenuSubsystem::Get(this);
	if (Assets && Menus)
	{
		Menu = Cast<UPABMainMenuWidget>(Menus->OpenRootMenu(Assets->MainMenuWidget));
	}
	if (Menu)
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Menu->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
		Menu->OpenStartPageFromCommandLine();
	}
	if (Menus)
	{
		Menus->RefreshInfoDialog(); // e.g. why the last join failed
	}
	// Test helper: -PABDirectConnect=<address> joins like the Direct Connect menu, once per run.
	static bool bTestConnectDone = false;
	FString TestAddress;
	if (!bTestConnectDone && FParse::Value(FCommandLine::Get(), TEXT("PABDirectConnect="), TestAddress))
	{
		bTestConnectDone = true;
		if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
		{
			GI->JoinByAddress(TestAddress);
		}
	}
}

void APABMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPABMenuSubsystem* Menus = UPABMenuSubsystem::Get(this))
	{
		Menus->RemoveMenusOf(this);
	}
	Menu = nullptr;
	Super::EndPlay(EndPlayReason);
}
