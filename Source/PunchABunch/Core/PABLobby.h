// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Core/PABTypes.h"
#include "PABLobby.generated.h"

class UPABLobbyWidget;
class APABPlayerState;

UENUM()
enum class EPABLobbySetting : uint8
{
	Lives,
	Speed,
	Arena
};

/** Lobby screen: no pawns, players pick colors, toggle ready, host tunes the rules and starts. */
UCLASS()
class PUNCHABUNCH_API APABLobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APABLobbyGameMode();
	virtual void BeginPlay() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void Logout(AController* Exiting) override;
	virtual void Tick(float DeltaSeconds) override;

	void SetReady(APlayerController* PC, bool bReady);
	void CycleColor(APlayerController* PC, int32 Dir);
	void ChangeSetting(APlayerController* PC, EPABLobbySetting Setting, int32 Dir);
	void StartMatch(APlayerController* PC);

	bool AreAllGuestsReady() const;

protected:
	virtual void GenericPlayerInitialization(AController* C) override;
	bool IsColorTaken(int32 Index, const APABPlayerState* Except) const;
};

UCLASS()
class PUNCHABUNCH_API APABLobbyGameState : public AGameStateBase
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated) FPABMatchSettings Settings;
	UPROPERTY(Replicated) bool bStarting = false;
};

UCLASS()
class PUNCHABUNCH_API APABLobbyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APABLobbyPlayerController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(Server, Reliable) void ServerSetName(const FString& NewName);
	UFUNCTION(Server, Reliable) void ServerSetReady(bool bNewReady);
	UFUNCTION(Server, Reliable) void ServerCycleColor(int32 Dir);
	UFUNCTION(Server, Reliable) void ServerChangeSetting(EPABLobbySetting Setting, int32 Dir);
	UFUNCTION(Server, Reliable) void ServerStartMatch();

	void LeaveLobby();

private:
	/** Opens the host or guest lobby screen (needs the player state). */
	void OpenLobbyScreen();

	UPROPERTY(Transient) TObjectPtr<UPABLobbyWidget> Widget;
	bool bNameSent = false;
	bool bAutoReadySent = false;
};
