// Copyright Punch A Bunch.
#include "Core/PABGameState.h"

#include "Core/PABPlayerState.h"
#include "FX/PABMusic.h"
#include "Net/UnrealNetwork.h"

void APABGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APABGameState, Phase);
	DOREPLIFETIME(APABGameState, PhaseEndTime);
	DOREPLIFETIME(APABGameState, PlayStartTime);
	DOREPLIFETIME(APABGameState, CurrentGadget);
	DOREPLIFETIME(APABGameState, RoundNumber);
	DOREPLIFETIME(APABGameState, TotalRounds);
	DOREPLIFETIME(APABGameState, LivesPerRound);
	DOREPLIFETIME(APABGameState, SpeedMultiplier);
	DOREPLIFETIME(APABGameState, RoundWinner);
	DOREPLIFETIME(APABGameState, Champion);
	DOREPLIFETIME(APABGameState, ArenaName);
}

void APABGameState::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Phase();
}

void APABGameState::OnRep_Phase()
{
	if (UPABMusicSubsystem* Music = UPABMusicSubsystem::Get(this))
	{
		// Scoreboards are calm; warm-up, countdown and the fight itself are medium.
		const bool bScoreboard = Phase == EPABPhase::RoundEnd || Phase == EPABPhase::MatchEnd;
		Music->SetBaseMood(bScoreboard ? EPABMusicMood::Calm : EPABMusicMood::Medium);
	}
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

void APABGameState::GetStandings(TArray<APABPlayerState*>& Out) const
{
	GetSortedPlayers(Out);
	Out.StableSort([](const APABPlayerState& A, const APABPlayerState& B)
	{
		if (A.TotalPoints != B.TotalPoints) { return A.TotalPoints > B.TotalPoints; }
		if (A.RoundWins != B.RoundWins) { return A.RoundWins > B.RoundWins; }
		return A.Kills > B.Kills;
	});
}
