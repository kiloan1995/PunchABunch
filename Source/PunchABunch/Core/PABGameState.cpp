// Copyright Punch A Bunch.
#include "Core/PABGameState.h"

#include "Core/PABPlayerState.h"
#include "Net/UnrealNetwork.h"

void APABGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABGameState, Phase);
	DOREPLIFETIME(APABGameState, PhaseEndTime);
	DOREPLIFETIME(APABGameState, PlayStartTime);
	DOREPLIFETIME(APABGameState, CurrentGadget);
	DOREPLIFETIME(APABGameState, RoundNumber);
	DOREPLIFETIME(APABGameState, RoundsToWin);
	DOREPLIFETIME(APABGameState, LivesPerRound);
	DOREPLIFETIME(APABGameState, RoundWinner);
	DOREPLIFETIME(APABGameState, ArenaName);
}

float APABGameState::GetPhaseTimeLeft() const
{
	return PhaseEndTime > 0.f ? FMath::Max(0.f, PhaseEndTime - GetServerWorldTimeSeconds()) : 0.f;
}

void APABGameState::GetSortedPlayers(TArray<APABPlayerState*>& Out) const
{
	Out.Reset();
	for (APlayerState* PS : PlayerArray)
	{
		if (APABPlayerState* P = Cast<APABPlayerState>(PS))
		{
			Out.Add(P);
		}
	}
	Out.Sort([](const APABPlayerState& A, const APABPlayerState& B) { return A.ColorIndex < B.ColorIndex; });
}
