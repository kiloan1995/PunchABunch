// Copyright Punch A Bunch.
#include "Core/PABMenuGameMode.h"

#include "Camera/CameraActor.h"
#include "Core/PABGameInstance.h"
#include "EngineUtils.h"
#include "FX/PABAudio.h"
#include "UI/PABMainMenuWidget.h"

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
		SetViewTarget(*It);
		break;
	}
	if (UPABGameInstance* GI = GetGameInstance<UPABGameInstance>())
	{
		GI->PlayMusic(EPABMusic::Menu);
	}
	Menu = CreateWidget<UPABMainMenuWidget>(this, UPABMainMenuWidget::StaticClass());
	if (Menu)
	{
		Menu->AddToViewport();
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Menu->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
}
