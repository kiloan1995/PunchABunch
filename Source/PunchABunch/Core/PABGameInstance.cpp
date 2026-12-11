// Copyright Punch A Bunch.
#include "Core/PABGameInstance.h"

#include "Core/PABAssets.h"
#include "Core/PABGameUserSettings.h"
#include "Core/PABMenuGameMode.h"
#include "Core/PABSaveGame.h"
#include "Core/PABTuning.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GeneralProjectSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/OutputDevice.h"
#include "Misc/ScopeLock.h"
#include "HAL/PlatformProperties.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "PacketHandler.h"
#include "Misc/EngineVersion.h"
#include "HAL/PlatformProperties.h"
#include "Misc/Crc.h"
#include "Misc/NetworkVersion.h"
#include "Misc/PackageName.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "SocketSubsystem.h"
#include "UI/PABMenuSubsystem.h"
#include "UI/SPABPerfStats.h"
#include "UObject/UObjectGlobals.h"

FString UPABGameInstance::GetMenuMap()
{
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	return Assets ? UPABAssetSubsystem::GetMapName(Assets->MenuMap) : FString();
}

FString UPABGameInstance::GetLobbyMap()
{
	const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
	return Assets ? UPABAssetSubsystem::GetMapName(Assets->LobbyMap) : FString();
}

TSubclassOf<AGameModeBase> UPABGameInstance::OverrideGameModeClass(TSubclassOf<AGameModeBase> GameModeClass,
	const FString& MapName, const FString& Options, const FString& Portal) const
{
	const FString MenuMap = FPackageName::GetShortName(GetMenuMap());
	// MapName is the short map name; in PIE it carries a UEDPIE_<n>_ prefix.
	if (!MenuMap.IsEmpty() && MapName.EndsWith(MenuMap) && !UGameplayStatics::HasOption(Options, TEXT("listen")))
	{
		return APABMenuGameMode::StaticClass();
	}
	return Super::OverrideGameModeClass(GameModeClass, MapName, Options, Portal);
}

static const FName HostNameKey(TEXT("PABHOST"));
static const FName VersionKey(TEXT("PABVERSION"));
static const FName StrictVersionKey(TEXT("PABSTRICTVERSION"));
/** URL option a joining client sends its game version in. */
DEFINE_LOG_CATEGORY_STATIC(LogPABNet, Log, All);

static const TCHAR* VersionOption = TEXT("PABVersion");
/** Prefix of the PreLogin error for a version mismatch; the host's version follows. */
static const FString VersionRejectPrefix = TEXT("PABVersionMismatch:");

FString UPABGameInstance::GetGameVersion()
{
	return GetDefault<UGeneralProjectSettings>()->ProjectVersion;
}

void UPABGameInstance::CheckJoinVersion(const FString& Options, FString& ErrorMessage)
{
	if (!ErrorMessage.IsEmpty() || !UPABTuning::Get()->bRequireSameVersion)
	{
		return;
	}
	const FString ClientVersion = UGameplayStatics::ParseOption(Options, VersionOption);
	if (ClientVersion != GetGameVersion())
	{
		// The host's version on the first line, then its version report (split again in HandleVersionRejection).
		ErrorMessage = VersionRejectPrefix + GetGameVersion() + GetVersionReport();
	}
}

void UPABGameInstance::ShowInfoDialog(const FString& Title, const FString& Message)
{
	DialogTitle = Title;
	DialogMessage = Message;
	UE_LOG(LogPABNet, Warning, TEXT("Info dialog \"%s\":\n%s"), *Title, *Message);
	RefreshInfoDialog();
	OnServerListChanged.Broadcast();
}

void UPABGameInstance::CloseInfoDialog()
{
	DialogTitle.Reset();
	DialogMessage.Reset();
	RefreshInfoDialog();
	OnServerListChanged.Broadcast();
}

void UPABGameInstance::RefreshInfoDialog()
{
	for (ULocalPlayer* LP : GetLocalPlayers())
	{
		if (UPABMenuSubsystem* Menus = LP ? LP->GetSubsystem<UPABMenuSubsystem>() : nullptr)
		{
			Menus->RefreshInfoDialog();
		}
	}
}

void UPABGameInstance::ShowVersionMismatch(const FString& HostVersion, const FString& HostReport)
{
	StatusText = TEXT("That arena runs a different game version.");
	FString Message = FString::Printf(
		TEXT("This arena runs a different version of the game, so you can't join it.\n\nHost version:  %s\nYour version:  %s\n\nYou both need the same version to play together."),
		HostVersion.IsEmpty() ? TEXT("unknown") : *HostVersion, *GetGameVersion());
	Message += TEXT("\n\nThis machine:") + GetVersionReport();
	Message += TEXT("\n\nHost:") + (HostReport.IsEmpty() ? FString(TEXT("\n  (an older build that does not send its versions)")) : HostReport);
	ShowInfoDialog(TEXT("Different game version"), Message);
}

FString UPABGameInstance::GetVersionReport()
{
	// What the connection handshake and PreLogin compare, as this build sees it. One "\n  Name: value" per line.
	TStringBuilder<1024> Report;
	Report.Appendf(TEXT("\n  Game version: %s"), *GetGameVersion());
	Report.Appendf(TEXT("\n  Engine: %s (%s, %s)"), *FEngineVersion::Current().ToString(),
		ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName()), LexToString(FApp::GetBuildConfiguration()));
	Report.Appendf(TEXT("\n  Network version (checksum): %u"), FNetworkVersion::GetLocalNetworkVersion());
	Report.Appendf(TEXT("\n  Network changelist: %u"), FNetworkVersion::GetNetworkCompatibleChangelist());
	for (const FCustomVersion& Version : FNetworkVersion::GetNetworkCustomVersions().GetAllVersions())
	{
		Report.Appendf(TEXT("\n  %s: %d (compatible from %u)"), *Version.GetFriendlyName().ToString(), Version.Version,
			FNetworkVersion::GetCompatibleNetworkProtocolVersion(Version.Key));
	}
	return Report.ToString();
}

/**
 * Collects what the engine only logs about a connection attempt (LogNet), for the direct connect failure dialog:
 * - the host's network version and runtime features from a rejected handshake ("Server is incompatible with the
 *   local version of the game: RemoteNetworkVersion=.. vs LocalNetworkVersion=.., RemoteNetworkFeatures=.. vs ..");
 * - "Initial Connect Diagnostics: Sent 'N' packets in last 'T' seconds, no packets received yet." while nothing
 *   answers.
 */
class FPABConnectLogCapture : public FOutputDevice
{
public:
	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		static const FName LogNetName(TEXT("LogNet"));
		if (Category != LogNetName)
		{
			return;
		}
		if (FCString::Strstr(V, TEXT("RemoteNetworkVersion=")))
		{
			FScopeLock Lock(&Mutex);
			HandshakeLine = V;
		}
		else if (const TCHAR* Diag = FCString::Strstr(V, TEXT("Initial Connect Diagnostics: Sent '")))
		{
			FScopeLock Lock(&Mutex);
			DiagnosticPacketsSent += FCString::Atoi(Diag + FCString::Strlen(TEXT("Initial Connect Diagnostics: Sent '")));
		}
	}
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }

	/** Starts a new connection attempt. */
	void Reset()
	{
		FScopeLock Lock(&Mutex);
		HandshakeLine.Reset();
		DiagnosticPacketsSent = 0;
	}

	/** The host's side of a rejected handshake as report lines (empty if none was logged). */
	FString GetHostReport()
	{
		FScopeLock Lock(&Mutex);
		if (HandshakeLine.IsEmpty())
		{
			return FString();
		}
		auto Between = [this](const TCHAR* From, const TCHAR* To)
		{
			const int32 Start = HandshakeLine.Find(From);
			if (Start == INDEX_NONE)
			{
				return FString(TEXT("?"));
			}
			const int32 ValueStart = Start + FCString::Strlen(From);
			const int32 End = HandshakeLine.Find(To, ESearchCase::CaseSensitive, ESearchDir::FromStart, ValueStart);
			return HandshakeLine.Mid(ValueStart, End == INDEX_NONE ? MAX_int32 : End - ValueStart).TrimStartAndEnd();
		};
		return FString::Printf(TEXT("\n  Network version (checksum): %s\n  Network features: %s (this machine: %s)"),
			*Between(TEXT("RemoteNetworkVersion="), TEXT(" vs")),
			*Between(TEXT("RemoteNetworkFeatures="), TEXT(" vs")),
			*Between(TEXT("LocalNetworkFeatures="), TEXT("\n")));
	}

	int32 GetDiagnosticPacketsSent() { FScopeLock Lock(&Mutex); return DiagnosticPacketsSent; }

private:
	FCriticalSection Mutex;
	FString HandshakeLine;
	int32 DiagnosticPacketsSent = 0;
};

void UPABGameInstance::CaptureConnectAttempt(UNetDriver* NetDriver)
{
	if (PendingDirectAddress.IsEmpty())
	{
		return;
	}
	UNetConnection* Conn = NetDriver ? NetDriver->ServerConnection.Get() : nullptr;
	TStringBuilder<512> Attempt;
	if (!Conn)
	{
		Attempt << TEXT("\n  No connection was opened (the address could not be used or the attempt was cancelled).");
	}
	else
	{
		const bool bHandshakeDone = Conn->Handler.IsValid() && Conn->Handler->IsFullyInitialized();
		const bool bHeardBack = bHandshakeDone || Conn->InTotalPackets > 0
			|| (ConnectLog.IsValid() && !ConnectLog->GetHostReport().IsEmpty());
		Attempt.Appendf(TEXT("\n  Connection attempt: yes, to %s"), *Conn->LowLevelGetRemoteAddress(true));
		Attempt.Appendf(TEXT("\n  Host answered: %s"), bHeardBack ? TEXT("yes") : TEXT("no, not a single packet came back"));
		Attempt.Appendf(TEXT("\n  Handshake: %s"), bHandshakeDone ? TEXT("completed") : TEXT("not completed"));
		Attempt.Appendf(TEXT("\n  Connection state: %s"), LexToString(Conn->GetConnectionState()));
		Attempt.Appendf(TEXT("\n  Game packets after the handshake, sent / received: %d / %d (%d / %d bytes)"),
			Conn->OutTotalPackets, Conn->InTotalPackets, Conn->OutTotalBytes, Conn->InTotalBytes);
		if (ConnectLog.IsValid() && ConnectLog->GetDiagnosticPacketsSent() > 0)
		{
			Attempt.Appendf(TEXT("\n  Handshake packets sent without reply: %d"), ConnectLog->GetDiagnosticPacketsSent());
		}
		Attempt.Appendf(TEXT("\n  Time since start: %.1f s"), FPlatformTime::Seconds() - DirectConnectStartTime);
	}
	LastConnectAttempt = Attempt.ToString();
}

uint32 UPABGameInstance::GetNetworkChecksum()
{
	FString VersionString = FApp::GetProjectName();
	for (const FCustomVersion& Version : FNetworkVersion::GetNetworkCustomVersions().GetAllVersions())
	{
		VersionString += FString::Printf(TEXT(", %s: %d"), *Version.GetFriendlyName().ToString(), Version.Version);
	}
	const uint32 Checksum = FCrc::StrCrc32(*VersionString.ToLower());
	UE_LOG(LogTemp, Log, TEXT("PAB network version: %s (Checksum: %u)"), *VersionString, Checksum);
	return Checksum;
}

void UPABGameInstance::ShowDirectConnectFailure(const FString& Address, const FString& FailureType, const FString& Error)
{
	const bool bOutdated = Error.Contains(TEXT("outdated"), ESearchCase::IgnoreCase)
		|| Error.Contains(TEXT("incompatible"), ESearchCase::IgnoreCase);
	const FString HostReport = ConnectLog.IsValid() ? ConnectLog->GetHostReport() : FString();
	FString Message;
	FString Title;
	if (bOutdated)
	{
		Title = TEXT("Incompatible game");
		Message = FString::Printf(
			TEXT("The game at %s was reached, but it was built with a different engine version, so you can't play together."),
			*Address);
	}
	else
	{
		Title = TEXT("No arena found");
		Message = FString::Printf(
			TEXT("Could not reach a game at %s.\n\nCheck the address, make sure your friend is hosting, and that port 7777 (UDP) is open on their side."),
			*Address);
	}
	Message += FString::Printf(TEXT("\n\nEngine error: %s%s%s"), *FailureType, Error.IsEmpty() ? TEXT("") : TEXT(" - "), *Error);
	Message += TEXT("\n\nConnection:") + (LastConnectAttempt.IsEmpty() ? FString(TEXT("\n  (no details)")) : LastConnectAttempt);
	Message += TEXT("\n\nThis machine:") + GetVersionReport();
	if (!HostReport.IsEmpty())
	{
		Message += TEXT("\n\nHost (from the handshake):") + HostReport;
	}
	else
	{
		Message += TEXT("\n\nHost: it sent no versions back.");
	}
	ShowInfoDialog(Title, Message);
}

bool UPABGameInstance::HandleVersionRejection(const FString& Error)
{
	const int32 At = Error.Find(VersionRejectPrefix);
	if (At == INDEX_NONE)
	{
		return false;
	}
	const FString Rest = Error.Mid(At + VersionRejectPrefix.Len());
	FString HostVersion = Rest;
	FString HostReport;
	const int32 LineEnd = Rest.Find(TEXT("\n"));
	if (LineEnd != INDEX_NONE)
	{
		HostVersion = Rest.Left(LineEnd);
		HostReport = Rest.Mid(LineEnd);
	}
	ShowVersionMismatch(HostVersion.TrimStartAndEnd(), HostReport);
	return true;
}

void UPABGameInstance::Init()
{
	Super::Init();
	// The engine's connection handshake compares a checksum of the project version and the engine changelist
	// compiled into each package, and rejects a mismatch with a bare "outdated" error. Neither belongs there:
	// the project version is compared in PreLogin instead (CheckJoinVersion), which can tell the player both,
	// and the changelist can differ between the Windows and Mac packages of the same engine version, which
	// blocked cross-platform play. Keep the engine's network protocol versions, which must really match.
	FNetworkVersion::GetLocalNetworkVersionOverride.BindStatic(&UPABGameInstance::GetNetworkChecksum);
	FNetworkVersion::InvalidateNetworkChecksum();
#if !UE_BUILD_SHIPPING
	// Development builds log networking in detail, so a failed join can be read from the log.
	for (const TCHAR* Category : { TEXT("LogNet"), TEXT("LogNetVersion"), TEXT("LogHandshake"), TEXT("LogOnline"), TEXT("LogOnlineSession"), TEXT("LogPABLoading"), TEXT("LogPABNet") })
	{
		if (GEngine)
		{
			GEngine->Exec(nullptr, *FString::Printf(TEXT("Log %s Verbose"), Category));
		}
	}
#endif
	ConnectLog = MakeShared<FPABConnectLogCapture>();
	if (GLog)
	{
		GLog->AddOutputDevice(ConnectLog.Get());
	}
	LoadProfile();
	const UPABTuning* T = UPABTuning::Get();
	MatchSettings.Rounds = T->TournamentRounds;
	MatchSettings.LivesPerRound = T->LivesPerRound;
	// Test helper: -PABRounds=1 for quick tournaments.
	FParse::Value(FCommandLine::Get(), TEXT("PABRounds="), MatchSettings.Rounds);
	MatchSettings.Rounds = FMath::Max(1, MatchSettings.Rounds);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UPABGameInstance::HandleNetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &UPABGameInstance::HandleTravelFailure);
	}
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UPABGameInstance::HandlePostLoadMap);
}

FString UPABGameInstance::GetSaveSlot() const
{
	const FWorldContext* Context = GetWorldContext();
	if (Context && Context->WorldType == EWorldType::PIE)
	{
		return FString::Printf(TEXT("Profile_PIE%d"), Context->PIEInstance);
	}
	return TEXT("Profile");
}

void UPABGameInstance::LoadProfile()
{
	const UPABSaveGame* Save = Cast<UPABSaveGame>(UGameplayStatics::LoadGameFromSlot(GetSaveSlot(), 0));
	if (Save)
	{
		LastDirectAddress = Save->LastDirectAddress;
	}
	if (Save && !Save->PlayerName.IsEmpty())
	{
		PlayerName = Save->PlayerName;
		return;
	}
	PlayerName = FString::Printf(TEXT("Wizard%03d"), FMath::RandRange(1, 999));
	// Saved right away, so the random name stays the player's until they change it.
	SaveProfile();
}

void UPABGameInstance::SaveProfile() const
{
	UPABSaveGame* Save = Cast<UPABSaveGame>(UGameplayStatics::CreateSaveGameObject(UPABSaveGame::StaticClass()));
	Save->PlayerName = PlayerName;
	Save->LastDirectAddress = LastDirectAddress;
	if (!UGameplayStatics::SaveGameToSlot(Save, GetSaveSlot(), 0))
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not save the player profile to slot %s."), *GetSaveSlot());
	}
}

void UPABGameInstance::SetPlayerName(const FString& NewName)
{
	const FString Clean = NewName.TrimStartAndEnd().Left(16).TrimStartAndEnd();
	if (Clean.IsEmpty() || Clean == PlayerName)
	{
		return;
	}
	PlayerName = Clean;
	SaveProfile();
}

void UPABGameInstance::HandlePostLoadMap(UWorld* LoadedWorld)
{
	// A map loaded as a client means the direct connect reached its host.
	if (LoadedWorld && LoadedWorld->GetGameInstance() == this && LoadedWorld->GetNetMode() == NM_Client)
	{
		PendingDirectAddress.Reset();
	}
	ShowPerfStats(LoadedWorld);
}

void UPABGameInstance::ShowPerfStats(UWorld* LoadedWorld)
{
	UGameViewportClient* Viewport = GetGameViewportClient();
	if (!Viewport || (LoadedWorld && LoadedWorld->GetGameInstance() != this))
	{
		return;
	}
	if (!PerfStats.IsValid())
	{
		PerfStats = SNew(SPABPerfStats);
	}
	// Above every other HUD/menu layer.
	Viewport->RemoveViewportWidgetContent(PerfStats.ToSharedRef());
	Viewport->AddViewportWidgetContent(PerfStats.ToSharedRef(), 10000);
}

void UPABGameInstance::OnStart()
{
	Super::OnStart();
	ShowPerfStats();
	if (const UPABGameUserSettings* Settings = UPABGameUserSettings::Get())
	{
		Settings->ApplyAudio(this);
	}
}

void UPABGameInstance::Shutdown()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	if (GLog && ConnectLog.IsValid())
	{
		GLog->RemoveOutputDevice(ConnectLog.Get());
	}
	ConnectLog.Reset();
	if (PerfStats.IsValid())
	{
		if (UGameViewportClient* Viewport = GetGameViewportClient())
		{
			Viewport->RemoveViewportWidgetContent(PerfStats.ToSharedRef());
		}
		PerfStats.Reset();
	}
	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	Super::Shutdown();
}

IOnlineSessionPtr UPABGameInstance::GetSessions() const
{
	const IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld());
	return OSS ? OSS->GetSessionInterface() : nullptr;
}

void UPABGameInstance::StartListenServer()
{
	bMatchInProgress = false;
	bFromLobby = false;
	RoundIndex = 0;
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetLobbyMap()), true, TEXT("listen"));
}

void UPABGameInstance::BuildArenaOrder(const FString& FirstMap)
{
	ArenaOrder.Reset();
	const TArray<FPABArenaInfo>& Arenas = PAB::GetArenas();
	const int32 Rounds = FMath::Max(1, MatchSettings.Rounds);
	if (Arenas.Num() == 0)
	{
		return;
	}
	if (Arenas.IsValidIndex(MatchSettings.ArenaIndex))
	{
		ArenaOrder.Init(Arenas[MatchSettings.ArenaIndex].Map, Rounds);
		return;
	}

	TArray<FString> Bag;
	while (ArenaOrder.Num() < Rounds)
	{
		if (Bag.Num() == 0)
		{
			for (const FPABArenaInfo& Arena : Arenas)
			{
				Bag.Add(Arena.Map);
			}
			for (int32 i = Bag.Num() - 1; i > 0; --i)
			{
				Bag.Swap(i, FMath::RandRange(0, i));
			}
			// No back-to-back repeat across bag refills.
			if (ArenaOrder.Num() > 0 && Bag.Num() > 1 && Bag[0] == ArenaOrder.Last())
			{
				Bag.Swap(0, Bag.Num() - 1);
			}
		}
		ArenaOrder.Add(Bag[0]);
		Bag.RemoveAt(0);
	}

	if (!FirstMap.IsEmpty() && ArenaOrder[0] != FirstMap)
	{
		const int32 Found = ArenaOrder.IndexOfByKey(FirstMap);
		if (Found != INDEX_NONE)
		{
			ArenaOrder.Swap(0, Found);
		}
		else
		{
			ArenaOrder[0] = FirstMap;
		}
		if (ArenaOrder.Num() > 1 && ArenaOrder[1] == ArenaOrder[0])
		{
			ArenaOrder.Swap(1, ArenaOrder.Num() - 1);
		}
	}
}

FString UPABGameInstance::GetArenaMapForRound(int32 Round) const
{
	if (ArenaOrder.IsValidIndex(Round))
	{
		return ArenaOrder[Round];
	}
	const TArray<FPABArenaInfo>& Arenas = PAB::GetArenas();
	return Arenas.Num() > 0 ? Arenas[FMath::Abs(Round) % Arenas.Num()].Map : GetLobbyMap();
}

void UPABGameInstance::CancelPendingJoin()
{
	// While a join is still connecting, the world counts as a client: opening the lobby as a listen server
	// then spawns no game mode and the local login fails fatally ("Couldn't spawn player").
	// The address is cleared first, so a failure the cancel may report shows no "No arena found" dialog.
	const FString Abandoned = MoveTemp(PendingDirectAddress);
	PendingDirectAddress.Reset();
	FWorldContext* Context = GetWorldContext();
	if (GEngine && Context && Context->PendingNetGame)
	{
		UE_LOG(LogPABNet, Log, TEXT("Cancelling the pending join%s"),
			Abandoned.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" to %s"), *Abandoned));
		GEngine->CancelPending(Context->World());
	}
}

void UPABGameInstance::HostGame()
{
	CancelPendingJoin();
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		StartListenServer();
		return;
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = true;
	Settings.bShouldAdvertise = true;
	Settings.NumPublicConnections = MaxPlayers;
	Settings.bAllowJoinInProgress = true;
	Settings.bUsesPresence = false;
	Settings.bUseLobbiesIfAvailable = false;
	Settings.bAllowJoinViaPresence = false;
	Settings.Set(HostNameKey, PlayerName, EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(VersionKey, GetGameVersion(), EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(StrictVersionKey, UPABTuning::Get()->bRequireSameVersion, EOnlineDataAdvertisementType::ViaOnlineService);

	StatusText = TEXT("Opening the arena...");
	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &UPABGameInstance::OnCreateSessionComplete));
	if (!Sessions->CreateSession(0, NAME_GameSession, Settings))
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		StartListenServer();
	}
}

void UPABGameInstance::OnCreateSessionComplete(FName SessionName, bool bSuccess)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	}
	StartListenServer();
}

void UPABGameInstance::RefreshServers()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || bSearching)
	{
		return;
	}
	Search = MakeShared<FOnlineSessionSearch>();
	Search->bIsLanQuery = true;
	Search->MaxSearchResults = 32;
	Search->TimeoutInSeconds = 3.f;
	bSearching = true;
	StatusText = TEXT("Searching the local network...");
	FoundServers.Reset();
	OnServerListChanged.Broadcast();
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UPABGameInstance::OnFindSessionsComplete));
	if (!Sessions->FindSessions(0, Search.ToSharedRef()))
	{
		OnFindSessionsComplete(false);
	}
}

void UPABGameInstance::OnFindSessionsComplete(bool bSuccess)
{
	bSearching = false;
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	}
	FoundServers.Reset();
	if (Search.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : Search->SearchResults)
		{
			FPABServerEntry Entry;
			if (!Result.Session.SessionSettings.Get(HostNameKey, Entry.HostName))
			{
				Entry.HostName = Result.Session.OwningUserName;
			}
			Entry.MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
			Entry.Players = Entry.MaxPlayers - Result.Session.NumOpenPublicConnections;
			Entry.Ping = Result.PingInMs;
			Result.Session.SessionSettings.Get(VersionKey, Entry.Version);
			Result.Session.SessionSettings.Get(StrictVersionKey, Entry.bRequiresSameVersion);
			FoundServers.Add(Entry);
		}
	}
	StatusText = FoundServers.Num() > 0
		? FString::Printf(TEXT("Found %d game(s)."), FoundServers.Num())
		: TEXT("No games found. Ask a friend to host.");
	OnServerListChanged.Broadcast();
}

void UPABGameInstance::JoinServer(int32 Index)
{
	CancelPendingJoin();
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || !Search.IsValid() || !Search->SearchResults.IsValidIndex(Index))
	{
		return;
	}
	if (FoundServers.IsValidIndex(Index))
	{
		const FPABServerEntry& Entry = FoundServers[Index];
		if (Entry.bRequiresSameVersion && Entry.Version != GetGameVersion())
		{
			ShowVersionMismatch(Entry.Version, FString());
			return;
		}
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
	PendingDirectAddress.Reset();
	StatusText = TEXT("Joining...");
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UPABGameInstance::OnJoinSessionComplete));
	Sessions->JoinSession(0, NAME_GameSession, Search->SearchResults[Index]);
}

void UPABGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		return;
	}
	Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	FString Url;
	if (Result != EOnJoinSessionCompleteResult::Success || !Sessions->GetResolvedConnectString(SessionName, Url))
	{
		StatusText = TEXT("Could not join that game.");
		OnServerListChanged.Broadcast();
		return;
	}
	TravelToSession(Url);
}

bool UPABGameInstance::JoinByAddress(const FString& Address)
{
	const FString Clean = Address.TrimStartAndEnd();
	// A URL's separators would let the address smuggle in options or a map; a host name or IP never has them.
	static const TCHAR* Forbidden = TEXT(" \t?#/\\");
	bool bBad = Clean.IsEmpty();
	for (const TCHAR* C = Forbidden; *C && !bBad; ++C)
	{
		bBad = Clean.Contains(FString(1, C), ESearchCase::CaseSensitive);
	}
	if (bBad)
	{
		StatusText = TEXT("Enter the host's IP address, e.g. 192.168.0.12");
		OnServerListChanged.Broadcast();
		return false;
	}
	if (Clean != LastDirectAddress)
	{
		LastDirectAddress = Clean;
		SaveProfile();
	}
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		if (Sessions->GetNamedSession(NAME_GameSession))
		{
			Sessions->DestroySession(NAME_GameSession);
		}
	}
	CancelPendingJoin();
	PendingDirectAddress = Clean;
	LastConnectAttempt.Reset();
	DirectConnectStartTime = FPlatformTime::Seconds();
	if (ConnectLog.IsValid())
	{
		ConnectLog->Reset();
	}
	TravelToSession(Clean);
	StatusText = FString::Printf(TEXT("Connecting to %s..."), *Clean);
	OnServerListChanged.Broadcast();
	return true;
}

FString UPABGameInstance::GetLocalAddress()
{
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!Sockets)
	{
		return FString();
	}
	bool bCanBindAll = false;
	const TSharedRef<FInternetAddr> Addr = Sockets->GetLocalHostAddr(*GLog, bCanBindAll);
	return Addr->IsValid() ? Addr->ToString(false) : FString();
}

void UPABGameInstance::TravelToSession(const FString& Url)
{
	if (Url.IsEmpty())
	{
		return;
	}
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		StatusText = TEXT("Connecting...");
		// The host checks this in PreLogin (CheckJoinVersion).
		PC->ClientTravel(FString::Printf(TEXT("%s?%s=%s"), *Url, VersionOption, *GetGameVersion()), TRAVEL_Absolute);
	}
}

void UPABGameInstance::LeaveToMenu()
{
	bMatchInProgress = false;
	bFromLobby = false;
	RoundIndex = 0;
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		if (Sessions->GetNamedSession(NAME_GameSession))
		{
			Sessions->DestroySession(NAME_GameSession);
		}
	}
	UGameplayStatics::OpenLevel(GetWorld(), FName(*GetMenuMap()));
}

void UPABGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error)
{
	bMatchInProgress = false;
	UE_LOG(LogPABNet, Warning, TEXT("Network failure %s: %s%s"), ENetworkFailure::ToString(FailureType), *Error,
		PendingDirectAddress.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (direct connect to %s)"), *PendingDirectAddress));
	CaptureConnectAttempt(NetDriver);
	const FString DirectAddress = PendingDirectAddress;
	PendingDirectAddress.Reset();
	if (!HandleVersionRejection(Error))
	{
		StatusText = FString::Printf(TEXT("Connection lost: %s"), *Error);
		if (!DirectAddress.IsEmpty())
		{
			ShowDirectConnectFailure(DirectAddress, ENetworkFailure::ToString(FailureType), Error);
		}
	}
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		if (Sessions->GetNamedSession(NAME_GameSession))
		{
			Sessions->DestroySession(NAME_GameSession);
		}
	}
}

void UPABGameInstance::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error)
{
	bMatchInProgress = false;
	UE_LOG(LogPABNet, Warning, TEXT("Travel failure %s: %s%s"), ETravelFailure::ToString(FailureType), *Error,
		PendingDirectAddress.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (direct connect to %s)"), *PendingDirectAddress));
	CaptureConnectAttempt(World ? World->GetNetDriver() : nullptr);
	const FString DirectAddress = PendingDirectAddress;
	PendingDirectAddress.Reset();
	if (!HandleVersionRejection(Error))
	{
		StatusText = FString::Printf(TEXT("Travel failed: %s"), *Error);
		if (!DirectAddress.IsEmpty())
		{
			ShowDirectConnectFailure(DirectAddress, ETravelFailure::ToString(FailureType), Error);
		}
	}
}
