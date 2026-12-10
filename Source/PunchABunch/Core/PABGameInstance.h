// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Core/PABTypes.h"
#include "PABGameInstance.generated.h"

class FOnlineSessionSearch;
class SPABPerfStats;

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
	/** Arena map per round of the running tournament (built when the match starts). */
	TArray<FString> ArenaOrder;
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

	/**
	 * Picks the arena for every round: the chosen arena on repeat, or a random order that uses every
	 * arena once before any repeats and never plays the same one twice in a row.
	 * FirstMap (optional) is forced into round 1 for random orders (a match started inside an arena).
	 */
	void BuildArenaOrder(const FString& FirstMap = FString());
	FString GetArenaMapForRound(int32 Round) const;


private:
	IOnlineSessionPtr GetSessions() const;
	void StartListenServer();
	void OnCreateSessionComplete(FName SessionName, bool bSuccess);
	void OnFindSessionsComplete(bool bSuccess);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	/** Map loads clear the viewport, so the perf readout is added again after each one. */
	void ShowPerfStats(UWorld* LoadedWorld = nullptr);

	TSharedPtr<SPABPerfStats> PerfStats;
	FDelegateHandle PostLoadMapHandle;


	TSharedPtr<FOnlineSessionSearch> Search;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
};
