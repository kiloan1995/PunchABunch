// Copyright Punch A Bunch.
#include "Core/PABGameInstance.h"

#include "Core/PABGameUserSettings.h"
#include "Core/PABTuning.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "UI/SPABPerfStats.h"
#include "UObject/UObjectGlobals.h"

const FString UPABGameInstance::MenuMap = TEXT("/Game/PAB/Maps/L_MainMenu");
const FString UPABGameInstance::LobbyMap = TEXT("/Game/PAB/Maps/L_Lobby");

static const FName HostNameKey(TEXT("PABHOST"));

void UPABGameInstance::Init()
{
	Super::Init();
	PlayerName = FString::Printf(TEXT("Wizard%03d"), FMath::RandRange(1, 999));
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
	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UPABGameInstance::ShowPerfStats);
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
	UGameplayStatics::OpenLevel(GetWorld(), FName(*LobbyMap), true, TEXT("listen"));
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
	return Arenas.Num() > 0 ? Arenas[FMath::Abs(Round) % Arenas.Num()].Map : LobbyMap;
}

void UPABGameInstance::HostGame()
{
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
			FoundServers.Add(Entry);
		}
	}
	StatusText = FoundServers.Num() > 0
		? FString::Printf(TEXT("Found %d game(s)."), FoundServers.Num())
		: TEXT("No games found. Ask a friend to host, or join by IP.");
	OnServerListChanged.Broadcast();
}

void UPABGameInstance::JoinServer(int32 Index)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || !Search.IsValid() || !Search->SearchResults.IsValidIndex(Index))
	{
		return;
	}
	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		Sessions->DestroySession(NAME_GameSession);
	}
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
	JoinByAddress(Url);
}

void UPABGameInstance::JoinByAddress(const FString& Address)
{
	if (Address.IsEmpty())
	{
		return;
	}
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		StatusText = FString::Printf(TEXT("Connecting to %s..."), *Address);
		PC->ClientTravel(Address, TRAVEL_Absolute);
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
	UGameplayStatics::OpenLevel(GetWorld(), FName(*MenuMap));
}

void UPABGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& Error)
{
	StatusText = FString::Printf(TEXT("Connection lost: %s"), *Error);
	bMatchInProgress = false;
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
	StatusText = FString::Printf(TEXT("Travel failed: %s"), *Error);
	bMatchInProgress = false;
}
