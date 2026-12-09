// Copyright Punch A Bunch.
#include "Core/PABPlayerState.h"

#include "Net/UnrealNetwork.h"

void APABPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABPlayerState, ColorIndex);
	DOREPLIFETIME(APABPlayerState, Lives);
	DOREPLIFETIME(APABPlayerState, RoundWins);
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
	Kills = 0;
	Deaths = 0;
	Bonks = 0;
	HazardDeaths = 0;
}
