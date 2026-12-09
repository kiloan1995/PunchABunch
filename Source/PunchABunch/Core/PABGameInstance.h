// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Core/PABTypes.h"
#include "PABGameInstance.generated.h"

class FOnlineSessionSearch;
class UAudioComponent;
enum class EPABMusic : uint8;

USTRUCT()
struct FPABServerEntry
{
	GENERATED_BODY()
	UPROPERTY() FString HostName;
	UPROPERTY() int32 Players = 0;
	UPROPERTY() int32 MaxPlayers = 0;
	UPROPERTY() int32 Ping = 0;
};

/** Keeps match progress across arena travel and handles LAN sessions (OnlineSubsystemNull). */
UCLASS()
class PUNCHABUNCH_API UPABGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	static const FString MenuMap;
	static const FString LobbyMap;
	static const FString FirstArenaMap;
	static const FString SecondArenaMap;
	static constexpr int32 MaxPlayers = 8;

	virtual void Init() override;
	virtual void Shutdown() override;
	virtual void OnStart() override;

	// Match progress (server side)
	bool bMatchInProgress = false;
	/** The running match was started from the lobby screen and returns there when it ends. */
	bool bFromLobby = false;
	UPROPERTY() FPABMatchSettings MatchSettings;
	int32 RoundIndex = 0;
	EPABGadget LobbyGadget = EPABGadget::Glove;

	UPROPERTY() FString PlayerName;
	UPROPERTY() FString StatusText;
	UPROPERTY() TArray<FPABServerEntry> FoundServers;
	bool bSearching = false;

	DECLARE_MULTICAST_DELEGATE(FOnServerListChanged);
	FOnServerListChanged OnServerListChanged;

	void HostGame();
	void RefreshServers();
	void JoinServer(int32 Index);
	void JoinByAddress(const FString& Address);
	void LeaveToMenu();

	static FString GetArenaMap(EPABArenaTheme Arena);
	/** Map for the given round index according to the host's rotation setting. */
	FString GetArenaMapForRound(int32 Round) const;

	// Music (local)
	void PlayMusic(EPABMusic Music);
	void RefreshMusicVolume();

private:
	IOnlineSessionPtr GetSessions() const;
	void StartListenServer();
	void OnCreateSessionComplete(FName SessionName, bool bSuccess);
	void OnFindSessionsComplete(bool bSuccess);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);

	UPROPERTY(Transient) TObjectPtr<UAudioComponent> MusicComponent;
	EPABMusic CurrentMusic;

	TSharedPtr<FOnlineSessionSearch> Search;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
};
