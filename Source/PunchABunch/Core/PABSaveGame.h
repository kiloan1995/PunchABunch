// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "PABSaveGame.generated.h"

/** The player's profile, kept between sessions (Saved/SaveGames/<slot>.sav). Loaded and saved by UPABGameInstance. */
UCLASS()
class PUNCHABUNCH_API UPABSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Name shown to other players. Empty until the player picks one. */
	UPROPERTY() FString PlayerName;
	/** Last address typed into Direct Connect. */
	UPROPERTY() FString LastDirectAddress;
};
