// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/PABTypes.h"
#include "PABGameMode.generated.h"

class APABRider;
class APABPlayerState;
class APABGameState;
class APABArenaIsland;
class UPABGameInstance;

/**
 * Tournament ("Last Man Standing"): Lobby -> [Countdown -> Playing -> RoundEnd -> travel to the next arena] x Rounds -> MatchEnd -> Lobby.
 * Each round uses the next gadget (Magnet, Glove, Lance). The order in which riders run out of lives decides
 * their finish place; each place scores tournament points (UPABTuning::PlacementPoints). Most points after
 * the last round wins.
 */
UCLASS()
class PUNCHABUNCH_API APABGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APABGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void HandleSeamlessTravelPlayer(AController*& C) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override { return false; }
	virtual void RestartPlayer(AController* NewPlayer) override;

	/** Server: a rider died. Killer may be null (hazard / fall). */
	void KillRider(APABRider* Victim, APABPlayerState* Killer, EPABDeathCause Cause);

	void RequestStartMatch(APlayerController* Requestor);
	void RequestLobbyGadget(APlayerController* Requestor, EPABGadget Gadget);
	/** Host only, on the final scoreboard: takes everybody back to the lobby. */
	void RequestReturnToLobby(APlayerController* Requestor);
	/** Test helper: ends the running round now. The wizard with the most lives left wins, the others share 2nd. */
	void DebugEndRound();

	static EPABGadget GadgetForRound(int32 RoundIndex);

protected:
	void SetPhase(EPABPhase NewPhase, float Duration);
	void StartRoundHere();
	void BeginPlaying();
	void CheckRoundEnd();
	/** Gives everyone who ran out of lives this frame their finish place, then checks for the round end. */
	void ResolveEliminations();
	void QueueResolveEliminations();
	void EndRound(APABPlayerState* Winner);
	void EndMatch();
	void TravelToNextArena();
	void ReturnToLobby();
	/** Leaves the final scoreboard: travel to the lobby screen, or back to the in-arena warm-up. */
	void FinishMatch();
	void RespawnRider(APABRider* Rider);
	void RespawnEveryone();
	void ResetBarrels();
	void AssignColor(APABPlayerState* PS);
	AActor* PickSpawn(const AController* For) const;
	float Now() const;
	int32 GetLivesPerRound() const;
	FString GetCurrentMapPath() const;

	APABGameState* GetPABGameState() const;
	UPABGameInstance* GetPABGameInstance() const;

	UPROPERTY(Transient) TObjectPtr<APABArenaIsland> Island;
	bool bRoundResolved = false;
	/** Riders who lost their last life this frame: they share the same (best possible) place. */
	TArray<TWeakObjectPtr<APABPlayerState>> PendingEliminated;
	bool bResolveQueued = false;
	bool bFinishingMatch = false;
};
