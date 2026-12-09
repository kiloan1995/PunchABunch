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
	virtual void BeginPlay() override;

	UPROPERTY(ReplicatedUsing = OnRep_Phase, BlueprintReadOnly) EPABPhase Phase = EPABPhase::Lobby;
	/** Phase change on this machine (clients via replication, the server calls it from the game mode). */
	UFUNCTION() void OnRep_Phase();
	/** Server world time when the current phase ends (0 = open ended). */
	UPROPERTY(Replicated, BlueprintReadOnly) float PhaseEndTime = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly) float PlayStartTime = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly) EPABGadget CurrentGadget = EPABGadget::Glove;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundNumber = 0;
	/** Rounds in this tournament. */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 TotalRounds = 3;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 LivesPerRound = 3;
	/** Host's lobby setting; read by the broom movement on server and clients alike. */
	UPROPERTY(Replicated, BlueprintReadOnly) float SpeedMultiplier = 1.f;
	/** 1st place of the round that just ended (null on a shared 1st place). */
	UPROPERTY(Replicated, BlueprintReadOnly) TObjectPtr<APABPlayerState> RoundWinner;
	/** Tournament winner, set when the match ends. */
	UPROPERTY(Replicated, BlueprintReadOnly) TObjectPtr<APABPlayerState> Champion;
	UPROPERTY(Replicated, BlueprintReadOnly) FString ArenaName;

	float GetPhaseTimeLeft() const;
	/** Stable order by house color (player cards). */
	void GetSortedPlayers(TArray<APABPlayerState*>& Out) const;
	/** Tournament standings: points, then round wins, then knockouts. */
	void GetStandings(TArray<APABPlayerState*>& Out) const;
	bool IsLastRound() const { return RoundNumber >= TotalRounds; }
};
