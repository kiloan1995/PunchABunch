// Copyright Punch A Bunch.
#include "Core/PABGameInstance.h"

#include "Components/AudioComponent.h"
#include "Core/PABGameUserSettings.h"
#include "Core/PABTuning.h"
#include "Engine/Engine.h"
#include "FX/PABAudio.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"

const FString UPABGameInstance::MenuMap = TEXT("/Game/PAB/Maps/L_MainMenu");
const FString UPABGameInstance::LobbyMap = TEXT("/Game/PAB/Maps/L_Lobby");
const FString UPABGameInstance::FirstArenaMap = TEXT("/Game/PAB/Maps/L_Greenhouse");
const FString UPABGameInstance::SecondArenaMap = TEXT("/Game/PAB/Maps/L_Clocktower");

static const FName HostNameKey(TEXT("PABHOST"));

void UPABGameInstance::Init()
{
	Super::Init();
	PlayerName = FString::Printf(TEXT("Wizard%03d"), FMath::RandRange(1, 999));
	CurrentMusic = EPABMusic::None;
	const UPABTuning* T = UPABTuning::Get();
	MatchSettings.RoundsToWin = T->RoundsToWin;
	MatchSettings.LivesPerRound = T->LivesPerRound;
	// Test helper: -PABRoundsToWin=1 for quick matches.
	FParse::Value(FCommandLine::Get(), TEXT("PABRoundsToWin="), MatchSettings.RoundsToWin);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UPABGameInstance::HandleNetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &UPABGameInstance::HandleTravelFailure);
	}
}

void UPABGameInstance::OnStart()
{
	Super::OnStart();
	if (const UPABGameUserSettings* Settings = UPABGameUserSettings::Get())
	{
		Settings->ApplyAudio(this);
	}
}

void UPABGameInstance::Shutdown()
{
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

FString UPABGameInstance::GetArenaMap(EPABArenaTheme Arena)
{
	return Arena == EPABArenaTheme::Greenhouse ? FirstArenaMap : SecondArenaMap;
}

FString UPABGameInstance::GetArenaMapForRound(int32 Round) const
{
	switch (MatchSettings.Rotation)
	{
	case EPABArenaRotation::GreenhouseOnly: return FirstArenaMap;
	case EPABArenaRotation::ClocktowerOnly: return SecondArenaMap;
	default:
	{
		const bool bFirst = (Round % 2 == 0);
		const EPABArenaTheme Other = MatchSettings.FirstArena == EPABArenaTheme::Greenhouse ? EPABArenaTheme::Clocktower : EPABArenaTheme::Greenhouse;
		return GetArenaMap(bFirst ? MatchSettings.FirstArena : Other);
	}
	}
}

void UPABGameInstance::PlayMusic(EPABMusic Music)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (Music == CurrentMusic && MusicComponent && MusicComponent->IsPlaying())
	{
		RefreshMusicVolume();
		return;
	}
	if (MusicComponent)
	{
		MusicComponent->FadeOut(1.f, 0.f);
		MusicComponent = nullptr;
	}
	CurrentMusic = Music;
	USoundBase* Sound = PABAudio::GetMusic(Music);
	if (!Sound)
	{
		return;
	}
	const UPABGameUserSettings* Settings = UPABGameUserSettings::Get();
	const float Volume = Settings ? Settings->MusicVolume : 0.6f;
	MusicComponent = UGameplayStatics::CreateSound2D(World, Sound, FMath::Max(Volume, 0.001f), 1.f, 0.f, nullptr, true, false);
	if (MusicComponent)
	{
		MusicComponent->bIsUISound = true; // keep playing while paused / during travel
		MusicComponent->FadeIn(1.5f, FMath::Max(Volume, 0.001f));
	}
}

void UPABGameInstance::RefreshMusicVolume()
{
	if (MusicComponent)
	{
		const UPABGameUserSettings* Settings = UPABGameUserSettings::Get();
		MusicComponent->SetVolumeMultiplier(FMath::Max(Settings ? Settings->MusicVolume : 0.6f, 0.001f));
	}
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
