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
	UPROPERTY(Replicated, BlueprintReadOnly) int32 RoundWins = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Kills = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Deaths = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 Bonks = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) int32 HazardDeaths = 0;
	UPROPERTY(Replicated, BlueprintReadOnly) bool bIsHost = false;
	/** Lobby: ready to start. */
	UPROPERTY(Replicated, BlueprintReadOnly) bool bReady = false;

	bool IsEliminated() const { return Lives <= 0; }
	void ResetMatchStats();
};
