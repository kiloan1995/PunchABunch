// Copyright Punch A Bunch.
#include "Core/PABPlayerState.h"

#include "Net/UnrealNetwork.h"

void APABPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABPlayerState, ColorIndex);
	DOREPLIFETIME(APABPlayerState, Lives);
	DOREPLIFETIME(APABPlayerState, RoundWins);
	DOREPLIFETIME(APABPlayerState, TotalPoints);
	DOREPLIFETIME(APABPlayerState, RoundPlace);
	DOREPLIFETIME(APABPlayerState, RoundPoints);
	DOREPLIFETIME(APABPlayerState, RoundKills);
	DOREPLIFETIME(APABPlayerState, bInRound);
	DOREPLIFETIME(APABPlayerState, Kills);
	DOREPLIFETIME(APABPlayerState, Deaths);
	DOREPLIFETIME(APABPlayerState, Bonks);
	DOREPLIFETIME(APABPlayerState, HazardDeaths);
	DOREPLIFETIME(APABPlayerState, bIsHost);
	DOREPLIFETIME(APABPlayerState, bReady);
}

void APABPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (APABPlayerState* Target = Cast<APABPlayerState>(PlayerState))
	{
		Target->ColorIndex = ColorIndex;
		Target->Lives = Lives;
		Target->RoundWins = RoundWins;
		Target->TotalPoints = TotalPoints;
		Target->Kills = Kills;
		Target->Deaths = Deaths;
		Target->Bonks = Bonks;
		Target->HazardDeaths = HazardDeaths;
		Target->bIsHost = bIsHost;
		Target->bReady = false;
	}
}

void APABPlayerState::ResetMatchStats()
{
	RoundWins = 0;
	TotalPoints = 0;
	Kills = 0;
	Deaths = 0;
	Bonks = 0;
	HazardDeaths = 0;
	ResetRoundStats();
}

void APABPlayerState::ResetRoundStats()
{
	RoundPlace = 0;
	RoundPoints = 0;
	RoundKills = 0;
	bInRound = false;
}
