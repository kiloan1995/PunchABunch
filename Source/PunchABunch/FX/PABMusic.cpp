// Copyright Punch A Bunch.
#include "FX/PABMusic.h"

#include "Components/AudioComponent.h"
#include "Core/PABGameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

DEFINE_LOG_CATEGORY_STATIC(LogPABMusic, Log, All);

// ============================================================================ Settings

UPABMusicSettings::UPABMusicSettings()
{
	// Placeholders from Scripts/Content/make_audio.py; swap them in Project Settings.
	Calm.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/PAB/Audio/MUS_Menu.MUS_Menu")));
	Medium.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/PAB/Audio/MUS_Battle.MUS_Battle")));
	Quick.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/PAB/Audio/MUS_Quick.MUS_Quick")));
}

const FPABMusicLoop& UPABMusicSettings::GetLoop(EPABMusicMood Mood) const
{
	switch (Mood)
	{
	case EPABMusicMood::Medium: return Medium;
	case EPABMusicMood::Quick:  return Quick;
	default:                    return Calm;
	}
}

// ============================================================================ Subsystem

UPABMusicSubsystem* UPABMusicSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPABMusicSubsystem>() : nullptr;
}

bool UPABMusicSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && !IsRunningCommandlet();
}

void UPABMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Sounds.SetNum(NumMoods);
	Components.SetNum(NumMoods);
	LoadSounds();
	bInitialized = true;
}

void UPABMusicSubsystem::Deinitialize()
{
	bInitialized = false;
	for (int32 i = 0; i < NumMoods; ++i)
	{
		StopLayer(i);
	}
	Super::Deinitialize();
}

void UPABMusicSubsystem::LoadSounds()
{
	const UPABMusicSettings* Settings = UPABMusicSettings::Get();
	for (int32 i = 0; i < NumMoods; ++i)
	{
		const FPABMusicLoop& Loop = Settings->GetLoop(static_cast<EPABMusicMood>(i));
		USoundBase* Sound = Loop.Sound.IsNull() ? nullptr : Loop.Sound.LoadSynchronous();
		Sounds[i] = Sound;
		if (!Sound)
		{
			UE_LOG(LogPABMusic, Warning, TEXT("No sound for music loop %s (%s): that mood stays silent."),
				*UEnum::GetValueAsString(static_cast<EPABMusicMood>(i)), *Loop.Sound.ToString());
			continue;
		}
		if (USoundWave* Wave = Cast<USoundWave>(Sound); Wave && !Wave->bLooping)
		{
			UE_LOG(LogPABMusic, Warning, TEXT("%s is not set to loop; looping it at runtime. Tick 'Looping' on the asset."), *Sound->GetName());
			Wave->bLooping = true;
		}
		// Keep silent layers running (and in time) instead of letting the engine virtualize or restart them.
		Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	}

	if (Settings->SyncMode == EPABMusicSync::Layered)
	{
		float Reference = 0.f;
		for (USoundBase* Sound : Sounds)
		{
			if (!Sound)
			{
				continue;
			}
			const float Duration = Sound->GetDuration();
			if (Reference <= 0.f)
			{
				Reference = Duration;
			}
			else if (!FMath::IsNearlyEqual(Duration, Reference, 0.01f))
			{
				UE_LOG(LogPABMusic, Warning, TEXT("Layered music: loop lengths differ (%.3fs vs %.3fs), so the loops drift apart over time. Use loops of equal length or the Restart sync mode."), Duration, Reference);
			}
		}
	}
}

UAudioComponent* UPABMusicSubsystem::StartLayer(int32 Index)
{
	if (Components[Index] && Components[Index]->IsPlaying())
	{
		return Components[Index];
	}
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World || !Sounds[Index])
	{
		return nullptr;
	}
	// Persistent: not owned by any world, so it keeps playing through every level change.
	UAudioComponent* Comp = UGameplayStatics::CreateSound2D(World, Sounds[Index], 0.f, 1.f, 0.f, nullptr, true, false);
	if (Comp)
	{
		Comp->bIsUISound = true; // keeps playing while the game is paused
		Comp->Play(0.f);
		UE_LOG(LogPABMusic, Log, TEXT("Started music loop %s (%s)"), *UEnum::GetDisplayValueAsText(static_cast<EPABMusicMood>(Index)).ToString(), *Sounds[Index]->GetName());
	}
	Components[Index] = Comp;
	return Comp;
}

void UPABMusicSubsystem::StopLayer(int32 Index)
{
	if (Components.IsValidIndex(Index) && Components[Index])
	{
		Components[Index]->Stop();
		Components[Index] = nullptr;
	}
}

void UPABMusicSubsystem::SetBaseMood(EPABMusicMood Mood)
{
	BaseMood = Mood == EPABMusicMood::Calm ? EPABMusicMood::Calm : EPABMusicMood::Medium;
	if (BaseMood == EPABMusicMood::Calm)
	{
		ClearActions();
	}
}

void UPABMusicSubsystem::StartAction(FName Source)
{
	ActionSources.Add(Source);
}

void UPABMusicSubsystem::StopAction(FName Source)
{
	if (ActionSources.Remove(Source) > 0 && ActionSources.Num() == 0)
	{
		ActionTimeLeft = FMath::Max(ActionTimeLeft, UPABMusicSettings::Get()->ActionHoldTime);
	}
}

void UPABMusicSubsystem::TriggerAction(float Seconds)
{
	ActionTimeLeft = FMath::Max(ActionTimeLeft, Seconds + UPABMusicSettings::Get()->ActionHoldTime);
}

void UPABMusicSubsystem::ClearActions()
{
	ActionSources.Reset();
	ActionTimeLeft = 0.f;
}

EPABMusicMood UPABMusicSubsystem::GetTargetMood() const
{
	if (BaseMood == EPABMusicMood::Calm)
	{
		return EPABMusicMood::Calm;
	}
	return IsActionActive() ? EPABMusicMood::Quick : EPABMusicMood::Medium;
}

void UPABMusicSubsystem::Tick(float DeltaTime)
{
	// A long hitch (level load) must not skip a fade.
	const float Dt = FMath::Clamp(DeltaTime, 0.f, 0.1f);
	ActionTimeLeft = FMath::Max(0.f, ActionTimeLeft - Dt);

	const UPABMusicSettings* Settings = UPABMusicSettings::Get();
	const UPABGameUserSettings* UserSettings = UPABGameUserSettings::Get();
	const float MusicVolume = FMath::Clamp(UserSettings ? UserSettings->MusicVolume : 0.6f, 0.f, 1.f);
	const bool bLayered = Settings->SyncMode == EPABMusicSync::Layered;
	const EPABMusicMood Target = GetTargetMood();
	const float FadeTime = Settings->GetLoop(Target).FadeInTime;
	const float Step = FadeTime > KINDA_SMALL_NUMBER ? Dt / FadeTime : 1.f;

	// Layered: every loop starts on the same frame, so they share one timeline.
	if (bLayered && !bLayeredStarted)
	{
		bool bAll = true;
		for (int32 i = 0; i < NumMoods; ++i)
		{
			bAll &= !Sounds[i] || StartLayer(i) != nullptr;
		}
		bLayeredStarted = bAll;
	}

	FString DebugText;
	for (int32 i = 0; i < NumMoods; ++i)
	{
		FLayer& Layer = Layers[i];
		const float Goal = i == static_cast<int32>(Target) ? 1.f : 0.f;
		Layer.Weight = Goal > Layer.Weight ? FMath::Min(Goal, Layer.Weight + Step) : FMath::Max(Goal, Layer.Weight - Step);

		UAudioComponent* Comp = Components[i];
		if (!bLayered)
		{
			if (Layer.Weight > 0.f && (!Comp || !Comp->IsPlaying()))
			{
				Comp = StartLayer(i); // fades in from the top of the loop
			}
			else if (Layer.Weight <= 0.f && Comp)
			{
				StopLayer(i);
				Comp = nullptr;
			}
		}
		else if (bLayeredStarted && Sounds[i] && (!Comp || !Comp->IsPlaying()))
		{
			UE_LOG(LogPABMusic, Warning, TEXT("Music layer %d stopped unexpectedly; restarting it (it may now be out of sync)."), i);
			Comp = StartLayer(i);
		}

		// Equal-power curve: a crossfade between two loops keeps the loudness steady.
		const float Gain = FMath::Sin(Layer.Weight * HALF_PI);
		const float LoopVolume = Settings->GetLoop(static_cast<EPABMusicMood>(i)).Volume;
		if (Comp)
		{
			Comp->SetVolumeMultiplier(MusicVolume * LoopVolume * Gain);
		}
		if (bDebug)
		{
			DebugText += FString::Printf(TEXT("  %s %.2f%s"), *UEnum::GetDisplayValueAsText(static_cast<EPABMusicMood>(i)).ToString(), Gain, Comp && Comp->IsPlaying() ? TEXT("") : TEXT(" (stopped)"));
		}
	}

	if (bDebug && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor::Cyan,
			FString::Printf(TEXT("Music -> %s%s |%s"), *UEnum::GetDisplayValueAsText(Target).ToString(),
				IsActionActive() ? *FString::Printf(TEXT(" (action %.1fs, %d held)"), ActionTimeLeft, ActionSources.Num()) : TEXT(""), *DebugText));
	}
}

// ============================================================================ Console

namespace
{
	UPABMusicSubsystem* MusicFromWorld(UWorld* World)
	{
		return UPABMusicSubsystem::Get(World);
	}

	FAutoConsoleCommandWithWorldAndArgs CmdAction(
		TEXT("pab.Music.Action"),
		TEXT("Triggers an action moment (quick music). Arg: seconds, default 8."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPABMusicSubsystem* Music = MusicFromWorld(World))
			{
				Music->TriggerAction(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 8.f);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdMood(
		TEXT("pab.Music.Mood"),
		TEXT("Sets the base music mood: calm or medium (the game phase overrides it on its next change)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPABMusicSubsystem* Music = MusicFromWorld(World))
			{
				const bool bCalm = Args.Num() > 0 && Args[0].Equals(TEXT("calm"), ESearchCase::IgnoreCase);
				Music->SetBaseMood(bCalm ? EPABMusicMood::Calm : EPABMusicMood::Medium);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdDebug(
		TEXT("pab.Music.Debug"),
		TEXT("Toggles an on-screen readout of the music layers."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPABMusicSubsystem* Music = MusicFromWorld(World))
			{
				Music->bDebug = !Music->bDebug;
			}
		}));
}
