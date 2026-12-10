// Copyright Punch A Bunch.
#include "Core/PABGameUserSettings.h"

#include "AudioDevice.h"
#include "Core/PABGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UPABGameUserSettings* UPABGameUserSettings::Get()
{
	return GEngine ? Cast<UPABGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

UPABGameUserSettings::UPABGameUserSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The base constructor runs its own SetToDefaults (no virtual dispatch yet), so set the cap here too.
	FrameRateLimit = DefaultFrameRateLimit;
}

void UPABGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();
	FrameRateLimit = DefaultFrameRateLimit;
	MasterVolume = 1.f;
	MusicVolume = 0.6f;
	SfxVolume = 0.9f;
}

void UPABGameUserSettings::ApplyAudio(const UObject* WorldContext) const
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	if (FAudioDeviceHandle Device = World->GetAudioDevice())
	{
		Device->SetTransientPrimaryVolume(FMath::Clamp(MasterVolume, 0.f, 1.f));
	}
}
