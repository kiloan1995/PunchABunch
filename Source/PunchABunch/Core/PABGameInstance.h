// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Core/PABTypes.h"
#include "PABGameInstance.generated.h"

class FOnlineSessionSearch;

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
	static const FString FirstArenaMap;
	static const FString SecondArenaMap;
	static constexpr int32 MaxPlayers = 8;

	virtual void Init() override;
	virtual void Shutdown() override;

	// Match progress (server side)
	bool bMatchInProgress = false;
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

private:
	IOnlineSessionPtr GetSessions() const;
	void StartListenServer();
	void OnCreateSessionComplete(FName SessionName, bool bSuccess);
	void OnFindSessionsComplete(bool bSuccess);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);

	TSharedPtr<FOnlineSessionSearch> Search;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
};
