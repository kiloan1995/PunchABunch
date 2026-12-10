// Copyright Punch A Bunch.
#include "FX/PABAudio.h"

#include "Core/PABAssets.h"
#include "Core/PABGameUserSettings.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace PABAudio
{
	void Play(const UObject* WorldContext, EPABSfx Sfx, float Volume, float PitchJitter)
	{
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!World || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		const UPABAssetLibrary* Assets = UPABAssetSubsystem::Get();
		USoundBase* Sound = Assets ? Assets->Sfx.FindRef(Sfx) : nullptr;
		if (!Sound)
		{
			return;
		}
		const UPABGameUserSettings* Settings = UPABGameUserSettings::Get();
		const float SfxVolume = Settings ? Settings->SfxVolume : 1.f;
		if (SfxVolume * Volume <= 0.001f)
		{
			return;
		}
		const float Pitch = 1.f + FMath::FRandRange(-PitchJitter, PitchJitter);
		UGameplayStatics::PlaySound2D(World, Sound, SfxVolume * Volume, Pitch);
	}
}
