// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "PABMenuGameMode.generated.h"

class UPABMainMenuWidget;

/** Main menu: no pawn, just the menu widget over a cozy background camera. */
UCLASS()
class PUNCHABUNCH_API APABMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	APABMenuGameMode();
};

UCLASS()
class PUNCHABUNCH_API APABMenuPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	APABMenuPlayerController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
	UPROPERTY(Transient) TObjectPtr<UPABMainMenuWidget> Menu;
};
