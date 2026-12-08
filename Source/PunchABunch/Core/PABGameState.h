// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/PABTypes.h"
#include "PABGameState.generated.h"

class APABPlayerState;

UCLASS()
class PUNCHABUNCH_API APABGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly) EPABPhase Phase = EPABPhase::Lobby;
	/** Server world time when the current phase ends (0 = open ended). */
	UPROPERTY(Replicated, BlueprintReadOnly) float PhaseEndTime = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly) float PlayStartTime = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly) EPABGadget CurrentGadget = EPABGadget::Glove;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundNumber = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundsToWin = 3;
	UPROPERTY(Replicated, BlueprintReadOnly) TObjectPtr<APABPlayerState> RoundWinner;
	UPROPERTY(Replicated, BlueprintReadOnly) FString ArenaName;
	UPROPERTY(Replicated, BlueprintReadOnly) bool bSuddenDeath = false;

	float GetPhaseTimeLeft() const;
	void GetSortedPlayers(TArray<APABPlayerState*>& Out) const;
};
