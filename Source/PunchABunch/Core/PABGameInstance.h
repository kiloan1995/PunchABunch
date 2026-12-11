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
	/** The host's game version (empty for hosts that don't advertise one). */
	UPROPERTY() FString Version;
	/** The host only accepts players with its own version. */
	UPROPERTY() bool bRequiresSameVersion = false;
};

/** Keeps match progress across arena travel and handles LAN sessions (OnlineSubsystemNull). */
UCLASS()
class PUNCHABUNCH_API UPABGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Long package names of the menu and lobby maps, from the asset library. */
	static FString GetMenuMap();
	static FString GetLobbyMap();
	static constexpr int32 MaxPlayers = 10;

	virtual void Init() override;
	virtual void Shutdown() override;
	virtual void OnStart() override;
	/**
	 * The main menu and the lobby can share one map (they do: both are L_Lobby). Its World Settings pick the
	 * lobby game mode; opened without "listen" (game start, leaving to the menu) it gets the menu game mode
	 * instead. Hosting always opens the lobby as a listen server.
	 */
	virtual TSubclassOf<AGameModeBase> OverrideGameModeClass(TSubclassOf<AGameModeBase> GameModeClass, const FString& MapName,
		const FString& Options, const FString& Portal) const override;

	// Match progress (server side)
	bool bMatchInProgress = false;
	/** The running match was started from the lobby screen and returns there when it ends. */
	bool bFromLobby = false;
	UPROPERTY() FPABMatchSettings MatchSettings;
	int32 RoundIndex = 0;
	/** Arena map per round of the running tournament (built when the match starts). */
	TArray<FString> ArenaOrder;
	EPABGadget LobbyGadget = EPABGadget::Lance;

	/** Loaded from the savegame in Init (a random WizardNNN until the player picks one). Change it with SetPlayerName. */
	UPROPERTY() FString PlayerName;
	/** Cleans up the name (trimmed, at most 16 characters) and saves it. Empty names are ignored. */
	void SetPlayerName(const FString& NewName);
	UPROPERTY() FString StatusText;
	UPROPERTY() TArray<FPABServerEntry> FoundServers;
	bool bSearching = false;

	DECLARE_MULTICAST_DELEGATE(FOnServerListChanged);
	/** Server list, status text or info dialog changed. */
	FOnServerListChanged OnServerListChanged;

	/** Info dialog with an OK button (WBP_PAB_Dialog via UPABMenuSubsystem; kept across map loads until dismissed). */
	FString DialogTitle;
	FString DialogMessage;
	void ShowInfoDialog(const FString& Title, const FString& Message);
	void CloseInfoDialog();
	/** Shows or hides the dialog widget of every local player to match DialogTitle / DialogMessage. */
	void RefreshInfoDialog();

	/** This build's game version: Project Settings > Description > Project Version. */
	static FString GetGameVersion();
	/** Server side, from the game modes' PreLogin: rejects a client whose version differs (if required). */
	static void CheckJoinVersion(const FString& Options, FString& ErrorMessage);

	void HostGame();
	/** Stops a join that is still connecting (a new host or join replaces it). */
	void CancelPendingJoin();
	void RefreshServers();
	void JoinServer(int32 Index);
	/**
	 * Direct Connect: joins a host by IP address or host name, with an optional ":port" (default 7777).
	 * False (and StatusText says why) if Address can't be one.
	 */
	bool JoinByAddress(const FString& Address);
	/** This machine's LAN address, for hosts to tell friends who use Direct Connect. Empty if unknown. */
	static FString GetLocalAddress();
	/** Last address typed into Direct Connect (saved with the profile). */
	UPROPERTY() FString LastDirectAddress;
	void LeaveToMenu();

	/**
	 * Picks the arena for every round: the chosen arena on repeat, or a random order that uses every
	 * arena once before any repeats and never plays the same one twice in a row.
	 * FirstMap (optional) is forced into round 1 for random orders (a match started inside an arena).
	 */
	void BuildArenaOrder(const FString& FirstMap = FString());
	FString GetArenaMapForRound(int32 Round) const;


private:
	/** Savegame slot of this game instance (one per PIE instance, so PIE players keep their own names). */
	FString GetSaveSlot() const;
	void LoadProfile();
	void SaveProfile() const;

	IOnlineSessionPtr GetSessions() const;
	void StartListenServer();
	void OnCreateSessionComplete(FName SessionName, bool bSuccess);
	void OnFindSessionsComplete(bool bSuccess);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	/** Travels to a joined session's resolved connect string. */
	void TravelToSession(const FString& Url);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	/** Turns a version rejection from the host into the info dialog. True if Error was one. */
	bool HandleVersionRejection(const FString& Error);
	/** HostReport: the host's GetVersionReport lines, sent with its rejection (empty from older hosts). */
	void ShowVersionMismatch(const FString& HostVersion, const FString& HostReport);
	/** Notes how far a direct connect got (connection, answer, handshake, packets) for the failure dialog. */
	void CaptureConnectAttempt(UNetDriver* NetDriver);
	/** FailureType: the engine's ENetworkFailure / ETravelFailure name; Error: its message. */
	void ShowDirectConnectFailure(const FString& Address, const FString& FailureType, const FString& Error);
	/** "\n  Name: value" lines for the join failure dialogs: game, engine and network protocol versions of this build. */
	static FString GetVersionReport();
	/** Engine network compatibility checksum without the platform-specific changelist (see Init). */
	static uint32 GetNetworkChecksum();
	/** Map loads clear the viewport, so the perf readout is added again after each one. */
	void ShowPerfStats(UWorld* LoadedWorld = nullptr);

	/** PostLoadMapWithWorld: perf readout, and the end of a pending direct connect. */
	void HandlePostLoadMap(UWorld* LoadedWorld);

	/** Address of a Direct Connect attempt until it reaches the host; a failure meanwhile opens the info dialog. */
	FString PendingDirectAddress;

	TSharedPtr<SPABPerfStats> PerfStats;
	FDelegateHandle PostLoadMapHandle;
	/** What the engine only logs about a connection attempt (host versions from the handshake, unanswered packets). */
	TSharedPtr<class FPABConnectLogCapture> ConnectLog;
	/** CaptureConnectAttempt's lines for the last failed direct connect. */
	FString LastConnectAttempt;
	double DirectConnectStartTime = 0.0;


	TSharedPtr<FOnlineSessionSearch> Search;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
};
