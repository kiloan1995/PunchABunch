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
 * Round flow: Lobby -> Countdown -> Playing -> RoundEnd -> (travel to the other arena) -> ... -> MatchEnd -> Lobby.
 * Each round uses the next gadget (Magnet, Glove, Lance). Last wizard standing wins the round.
 */
UCLASS()
class PUNCHABUNCH_API APABGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APABGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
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

	static EPABGadget GadgetForRound(int32 RoundIndex);

protected:
	void SetPhase(EPABPhase NewPhase, float Duration);
	void StartRoundHere();
	void BeginPlaying();
	void CheckRoundEnd();
	void EndRound(APABPlayerState* Winner);
	void TravelToNextArena();
	void ReturnToLobby();
	void RespawnRider(APABRider* Rider);
	void RespawnEveryone();
	void ResetBarrels();
	void AssignColor(APABPlayerState* PS);
	AActor* PickSpawn(const AController* For) const;
	float Now() const;
	int32 GetLivesPerRound() const;

	APABGameState* GetPABGameState() const;
	UPABGameInstance* GetPABGameInstance() const;

	UPROPERTY(Transient) TObjectPtr<APABArenaIsland> Island;
	bool bRoundResolved = false;
};
