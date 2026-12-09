// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "PABPlayerState.generated.h"

UCLASS()
class PUNCHABUNCH_API APABPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void CopyProperties(APlayerState* PlayerState) override;

	UPROPERTY(Replicated, BlueprintReadOnly) int32 ColorIndex = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Lives = 3;
	/** Rounds finished in 1st place. */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundWins = 0;
	/** Tournament points summed over all finished rounds. */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 TotalPoints = 0;
	/** Finish place in the current round (1 = last one flying), 0 = not decided yet / not taking part. */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundPlace = 0;
	/** Points earned in the current round (valid once the round has ended). */
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundPoints = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundKills = 0;
	/** Was flying when the current round started (late joiners sit it out and score nothing). */
	UPROPERTY(Replicated, BlueprintReadOnly) bool bInRound = false;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Kills = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Deaths = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Bonks = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 HazardDeaths = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) bool bIsHost = false;
	/** Lobby: ready to start. */
	UPROPERTY(Replicated, BlueprintReadOnly) bool bReady = false;

	bool IsEliminated() const { return Lives <= 0; }
	void ResetMatchStats();
	void ResetRoundStats();
};
