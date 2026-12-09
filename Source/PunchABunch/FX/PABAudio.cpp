// Copyright Punch A Bunch.
#include "FX/PABAudio.h"

#include "Core/PABGameUserSettings.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace PABAudio
{
	static const TCHAR* SfxName(EPABSfx Sfx)
	{
		switch (Sfx)
		{
		case EPABSfx::Click:     return TEXT("Click");
		case EPABSfx::Hover:     return TEXT("Hover");
		case EPABSfx::Boost:     return TEXT("Boost");
		case EPABSfx::Jab:       return TEXT("Jab");
		case EPABSfx::Haymaker:  return TEXT("Haymaker");
		case EPABSfx::Hit:       return TEXT("Hit");
		case EPABSfx::Poof:      return TEXT("Poof");
		case EPABSfx::Push:      return TEXT("Push");
		case EPABSfx::Thrust:    return TEXT("Thrust");
		case EPABSfx::Clash:     return TEXT("Clash");
		case EPABSfx::Portal:    return TEXT("Portal");
		case EPABSfx::Prick:     return TEXT("Prick");
		case EPABSfx::Boing:     return TEXT("Boing");
		case EPABSfx::Countdown: return TEXT("Countdown");
		case EPABSfx::Go:        return TEXT("Go");
		case EPABSfx::RoundWin:  return TEXT("RoundWin");
		case EPABSfx::Ready:     return TEXT("Ready");
		case EPABSfx::Ignite:    return TEXT("Ignite");
		case EPABSfx::Sizzle:    return TEXT("Sizzle");
		case EPABSfx::Explosion: return TEXT("Explosion");
		default:                 return nullptr;
		}
	}

	static USoundBase* LoadQuiet(const FString& Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/PAB/Audio/%s.%s"), *Name, *Name);
		if (USoundBase* Found = FindObject<USoundBase>(nullptr, *Path))
		{
			return Found;
		}
		return LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	void Play(const UObject* WorldContext, EPABSfx Sfx, float Volume, float PitchJitter)
	{
		UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!World || World->GetNetMode() == NM_DedicatedServer)
		{
			return;
		}
		const TCHAR* Name = SfxName(Sfx);
		USoundBase* Sound = Name ? LoadQuiet(FString(TEXT("S_")) + Name) : nullptr;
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

	USoundBase* GetMusic(EPABMusic Music)
	{
		switch (Music)
		{
		case EPABMusic::Menu:   return LoadQuiet(TEXT("MUS_Menu"));
		case EPABMusic::Battle: return LoadQuiet(TEXT("MUS_Battle"));
		default:                return nullptr;
		}
	}
}
